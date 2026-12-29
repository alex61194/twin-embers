"""Rejection tests use newly generated synthetic files and new temporary Git history."""
import hashlib, json, subprocess, tempfile, unittest
from pathlib import Path
import source_audit as audit

def reviewed(files):
    doc={'schema':1,'technical_reference':audit.REFERENCE,'binary_release_approved':False,'files':[]}
    for name,raw in files.items():
        doc['files'].append({'path':name,'sha256':hashlib.sha256(raw).hexdigest(),
            'credit':'Synthetic test author','license':'MIT','basis':'Generated synthetic fixture','review_status':'reviewed'})
    return dict(files,**{audit.MANIFEST:json.dumps(doc).encode()})

def synthetic_png(data=b'synthetic'):
    def chunk(kind,body): return len(body).to_bytes(4,'big')+kind+body+b'\0\0\0\0'
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',b'\0'*13)+chunk(b'IDAT',data*8)+chunk(b'IEND',b'')

class Rejections(unittest.TestCase):
    def test_inventory_manifest_has_a_separate_bounded_size(self):
        files=reviewed({'README.md':b'a\n'})
        doc=json.loads(files[audit.MANIFEST])
        doc['review_note']='Reviewed inventory metadata. ' * 10000
        files[audit.MANIFEST]=json.dumps(doc).encode()
        self.assertGreater(len(files[audit.MANIFEST]),audit.LIMIT)
        self.assertLess(len(files[audit.MANIFEST]),audit.MANIFEST_LIMIT)
        self.assertEqual(audit.check(files),2)
        doc['review_note']='Reviewed inventory metadata. ' * 80000
        files[audit.MANIFEST]=json.dumps(doc).encode()
        with self.assertRaisesRegex(ValueError,'oversized'):
            audit.check(files)

    def test_manifest_size_allowance_does_not_apply_to_source(self):
        files=reviewed({'README.md':b'Reviewed source text.\n' * 14000})
        self.assertGreater(len(files['README.md']),audit.LIMIT)
        self.assertLess(len(files['README.md']),audit.MANIFEST_LIMIT)
        with self.assertRaisesRegex(ValueError,'oversized'):
            audit.check(files)

    def test_exact_missing_historical_review_only(self):
        complete=reviewed({'README.md':b'a\n','fix.py':b'print(1)\n'})
        doc=json.loads(complete[audit.MANIFEST])
        row=doc['files'].pop()
        files=dict(complete); files[audit.MANIFEST]=json.dumps(doc).encode()
        with self.assertRaises(ValueError): audit.check(files)
        self.assertEqual(audit.check(files,supplements=[row]),3)
        with self.assertRaises(ValueError): audit.check(complete,supplements=[row])
        for raw in (b'print(2)\n',b'print(1)\r\n'):
            changed=dict(files); changed['fix.py']=raw
            with self.assertRaises(ValueError): audit.check(changed,supplements=[row])
        with self.assertRaises(ValueError): audit.check(files,supplements=[row,row])
        with self.assertRaises(ValueError): audit.check(files,windows={b'print(1)\n'.ljust(64,b'x')},
            supplements=[dict(row,sha256='0'*64)])
        for name,raw in [('rom.gba',b'abc'),('bad.py',b'\0')]:
            valid=reviewed({name:raw}); manifest=json.loads(valid[audit.MANIFEST])
            bad=manifest['files'].pop(); valid[audit.MANIFEST]=json.dumps(manifest).encode()
            with self.assertRaises(ValueError): audit.check(valid,supplements=[bad])

    def test_retrospective_history_is_commit_scoped(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            def git(*args): return audit.git(root,*args)
            git('init','-q'); git('config','user.name','Synthetic'); git('config','user.email','synthetic@example.invalid')
            files=reviewed({'README.md':b'a\n','fix.py':b'print(1)\n'})
            doc=json.loads(files[audit.MANIFEST]); row=doc['files'].pop()
            files[audit.MANIFEST]=json.dumps(doc).encode()
            for name,raw in files.items():
                p=root/name; p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(raw)
            git('add','.'); git('commit','-qm','missing record')
            commit=git('rev-parse','HEAD').decode().strip()
            # A present-day review repairs that snapshot only.
            doc['files'].append(row); doc['historical_reviews']=[dict(row,commit=commit)]
            (root/audit.MANIFEST).write_text(json.dumps(doc))
            git('add','.'); git('commit','-qm','exact retrospective review')
            self.assertEqual(audit.history(root),2)
            for records in ([dict(row,commit='0'*40)], [dict(row,commit=commit,sha256='0'*64)],
                            [dict(row,commit=commit)]*2):
                doc['historical_reviews']=records
                (root/audit.MANIFEST).write_text(json.dumps(doc))
                with self.assertRaises(ValueError): audit.history(root)

    def test_exact_superseding_historical_review_only(self):
        # A snapshot whose file changed but whose record still names the old
        # bytes: a review may supersede that exact stale record, nothing else.
        old=reviewed({'README.md':b'a\n','fix.py':b'print(1)\n'})
        files=dict(old); files['fix.py']=b'print(2)\n'
        stale=json.loads(old[audit.MANIFEST])['files'][1]
        row=dict(stale,sha256=hashlib.sha256(b'print(2)\n').hexdigest(),supersedes=stale['sha256'])
        with self.assertRaisesRegex(ValueError,'Changed without review'): audit.check(files)
        self.assertEqual(audit.check(files,supplements=[row]),3)
        bad_rows=[dict(row,supersedes='0'*64),                       # not the snapshot's record
                  dict(row,sha256=stale['sha256']),                   # not the snapshot's bytes
                  {k:v for k,v in row.items() if k!='supersedes'},    # a plain record cannot replace
                  dict(row,review_status='pending'), dict(row,basis=''),
                  dict(row,path=audit.MANIFEST), dict(row,path='other.py')]
        for bad in bad_rows:
            with self.assertRaises(ValueError): audit.check(files,supplements=[bad])
        # Never overrides a record that already proves the bytes.
        current=dict(row,sha256=stale['sha256'],supersedes=stale['sha256'])
        with self.assertRaises(ValueError): audit.check(old,supplements=[current])
        with self.assertRaises(ValueError): audit.check(files,supplements=[row,row])
        # The superseded bytes still face every content check.
        payload=b'x=' + b'ab' * 300 + b'\n'
        files2=dict(old); files2['fix.py']=payload
        with self.assertRaisesRegex(ValueError,'Encoded payload'):
            audit.check(files2,supplements=[dict(row,sha256=hashlib.sha256(payload).hexdigest())])

    def test_superseding_review_is_commit_scoped(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            def git(*args): return audit.git(root,*args)
            git('init','-q'); git('config','user.name','Synthetic'); git('config','user.email','synthetic@example.invalid')
            files=reviewed({'README.md':b'a\n','fix.py':b'print(1)\n'})
            for name,raw in files.items():
                p=root/name; p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(raw)
            git('add','.'); git('commit','-qm','reviewed')
            (root/'fix.py').write_bytes(b'print(2)\n')
            git('add','.'); git('commit','-qm','changed, record forgotten')
            commit=git('rev-parse','HEAD').decode().strip()
            doc=json.loads(files[audit.MANIFEST]); stale=doc['files'][1]
            new=hashlib.sha256(b'print(2)\n').hexdigest()
            doc['files'][1]=dict(stale,sha256=new)
            doc['historical_reviews']=[dict(stale,sha256=new,supersedes=stale['sha256'],commit=commit)]
            (root/audit.MANIFEST).write_text(json.dumps(doc))
            git('add','.'); git('commit','-qm','record and superseding review')
            self.assertEqual(audit.history(root),3)
            first=git('rev-list','--max-parents=0','HEAD').decode().strip()
            for records in ([dict(doc['historical_reviews'][0],commit=first)], []):
                doc['historical_reviews']=records
                (root/audit.MANIFEST).write_text(json.dumps(doc))
                with self.assertRaises(ValueError): audit.history(root)

    def test_only_git_newline_normalization_is_equivalent(self):
        files=reviewed({'README.md':b'reviewed\r\ntext\r\n'})
        files['README.md']=b'reviewed\ntext\n'
        self.assertEqual(audit.check(files),2)
        files['README.md']=b'reviewed \ntext\n'
        with self.assertRaises(ValueError): audit.check(files)
    def test_valid_source(self):
        self.assertEqual(audit.check(reviewed({'README.md':b'Synthetic source\n'})),2)
    def test_missing_and_changed_review(self):
        files=reviewed({'README.md':b'a\n'})
        for name,raw in [('README.md',b'b\n'),('extra.py',b'print(1)\n')]:
            changed=files.copy(); changed[name]=raw
            with self.assertRaises(ValueError): audit.check(changed)
    def test_payload_paths_binary_and_modes(self):
        for name,raw in [('rom.gba',b'abc'),('romfs/x.txt',b'abc'),('data.py',b'\0'),('data.py',b'a'*(audit.LIMIT+1)),('data.py',b'"'+b'A'*600+b'"')]:
            with self.assertRaises(ValueError): audit.check(reviewed({name:raw}))
        files=reviewed({'data.py':b'print(1)\n'})
        with self.assertRaises(ValueError): audit.check(files,{name:'100755' for name in files})
    def test_media_images_only_in_docs_media(self):
        png=synthetic_png()
        jpg=b'\xff\xd8\xff\xe0'+b'\x10'*60+b'\xff\xd9'
        webp=b'RIFF'+(4+30).to_bytes(4,'little')+b'WEBP'+b'\x01'*30
        files=reviewed({'docs/media/a.png':png,'docs/media/b.jpg':jpg,'docs/media/c.webp':webp})
        self.assertEqual(audit.check(files),4)
        # Same image elsewhere, a nested folder, or another format: refused.
        for name in ('README.png','docs/a.png','docs/media/sub/a.png','docs/media/a.gif','docs/media/a.bin'):
            with self.assertRaises(ValueError): audit.check(reviewed({name:png}))
    def test_web_page_text_only_in_web(self):
        page={'web/index.html':b'<!doctype html>\n','web/style.css':b'body{}\n','web/app.js':b'1;\n','web/a.unistore':b'{}\n'}
        self.assertEqual(audit.check(reviewed(page)),5)
        for name in ('index.html','docs/app.js','web/sub/app.js','web/a.svg','web/a.wasm'):
            with self.assertRaises(ValueError): audit.check(reviewed({name:b'1;\n'}))
        with self.assertRaises(ValueError): audit.check(reviewed({'web/app.js':b'\0'}))
    def test_media_must_be_one_well_formed_image(self):
        png=synthetic_png()
        for name,raw in [('docs/media/a.png',png+b'trailing payload'),('docs/media/a.png',png[:-4]),
                         ('docs/media/a.png',b'GIF89a'+png[6:]),('docs/media/a.png',b'\0'*(audit.MEDIA_LIMIT+1)),
                         ('docs/media/a.jpg',b'\xff\xd8\xff\xe0'+b'x'*20+b'\xff\xd9payload'),
                         ('docs/media/a.webp',b'RIFF'+(40).to_bytes(4,'little')+b'WEBP'+b'\x01'*30),
                         ('docs/media/a.png',b'\x89PNG\r\n\x1a\n')]:
            with self.assertRaises(ValueError,msg=f'{name} {len(raw)}'): audit.check(reviewed({name:raw}))
    def test_media_hash_mode_and_rom_window(self):
        png=synthetic_png()
        files=reviewed({'docs/media/a.png':png})
        changed=dict(files); changed['docs/media/a.png']=synthetic_png(b'other')
        with self.assertRaisesRegex(ValueError,'without review'): audit.check(changed)
        with self.assertRaises(ValueError): audit.check(files,{name:'100755' for name in files})
        with self.assertRaisesRegex(ValueError,'ROM fragment'): audit.check(files,windows={png[8:72]})
    def test_media_survives_git_with_repository_attributes(self):
        # The PNG signature holds \r\n: without the docs/media rule in
        # .gitattributes, Git's eol=lf would rewrite it on add.
        attributes=(Path(audit.__file__).resolve().parents[1]/'.gitattributes').read_bytes()
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            def git(*args): return audit.git(root,*args)
            git('init','-q'); git('config','user.name','Synthetic'); git('config','user.email','synthetic@example.invalid')
            for name,raw in reviewed({'.gitattributes':attributes,'docs/media/a.png':synthetic_png(b'\r\n')}).items():
                path=root/name; path.parent.mkdir(parents=True,exist_ok=True); path.write_bytes(raw)
            git('add','.'); git('commit','-qm','synthetic image')
            self.assertEqual(audit.history(root),1)
    def test_owner_exclusion_of_a_removed_image_is_exact(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            def git(*args): return audit.git(root,*args)
            git('init','-q'); git('config','user.name','Synthetic'); git('config','user.email','synthetic@example.invalid')
            def write(files):
                for name,raw in files.items():
                    path=root/name; path.parent.mkdir(parents=True,exist_ok=True); path.write_bytes(raw)
            write(reviewed({'README.md':b'a\n'}))
            git('add','.'); git('commit','-qm','clean')
            big=synthetic_png(b'x'*(audit.MEDIA_LIMIT//8+16))
            self.assertGreater(len(big),audit.MEDIA_LIMIT)
            (root/'docs/media').mkdir(parents=True); (root/'docs/media/big.png').write_bytes(big)
            git('add','.'); git('commit','-qm','unreviewed oversized upload')
            commit=git('rev-parse','HEAD').decode().strip()
            (root/'docs/media/big.png').unlink()
            git('add','-A'); git('commit','-qm','removed again')
            files=reviewed({'README.md':b'a\n'}); doc=json.loads(files[audit.MANIFEST])
            row={'commit':commit,'path':'docs/media/big.png','sha256':hashlib.sha256(big).hexdigest(),'basis':'Synthetic owner decision'}
            def record(rows):
                doc['historical_exclusions']=rows; (root/audit.MANIFEST).write_text(json.dumps(doc))
                git('add','-A'); git('commit','-qm','record','--allow-empty')
            with self.assertRaises(ValueError): audit.history(root)
            record([row])
            self.assertEqual(audit.history(root),4)
            for rows in ([dict(row,sha256='0'*64)],[dict(row,commit='0'*40)],[dict(row,path='docs/a.png')],
                         [dict(row,basis='')],[row,row]):
                record(rows)
                with self.assertRaises(ValueError): audit.history(root)
            # The image must still be gone from the current tree.
            record([row]); (root/'docs/media/big.png').write_bytes(big)
            with self.assertRaises(ValueError): audit.history(root)
    def test_source_directive_rejected(self):
        with self.assertRaises(ValueError): audit.check(reviewed({'data.c':b'const u8 game[] = INCBIN_U8("x.bin");\n'}))
    def test_local_rom_window(self):
        raw=bytes(range(32,96))
        with self.assertRaises(ValueError): audit.check(reviewed({'test.txt':raw}),windows={raw})
    def test_policy_cannot_be_enabled(self):
        files=reviewed({'README.md':b'a\n'})
        doc=json.loads(files[audit.MANIFEST]); doc['binary_release_approved']=True
        files[audit.MANIFEST]=json.dumps(doc).encode()
        with self.assertRaises(ValueError): audit.check(files)
    def test_deleted_payload_still_rejected_in_history(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            def git(*args): return audit.git(root,*args)
            git('init','-q'); git('config','user.name','Synthetic'); git('config','user.email','synthetic@example.invalid')
            for name,raw in reviewed({'rom.gba':b'synthetic payload'}).items():
                path=root/name; path.parent.mkdir(parents=True,exist_ok=True); path.write_bytes(raw)
            git('add','.'); git('commit','-qm','synthetic bad fixture')
            (root/'rom.gba').unlink()
            for name,raw in reviewed({'README.md':b'clean synthetic\n'}).items():
                path=root/name; path.parent.mkdir(parents=True,exist_ok=True); path.write_bytes(raw)
            git('add','-A'); git('commit','-qm','synthetic deletion')
            with self.assertRaises(ValueError): audit.history(root)
    def run_gate(self,root,*extra):
        return subprocess.run([__import__('sys').executable,str(Path(audit.__file__)),'--root',str(root),'--release',*extra],capture_output=True,text=True)
    def decision(self,**changes):
        doc=json.loads((Path(audit.__file__).resolve().parents[1]/audit.DECISION).read_text(encoding='utf-8')); doc.update(changes); return doc
    def test_binary_policy_blocks_without_owner_decision(self):
        with tempfile.TemporaryDirectory() as tmp:
            result=self.run_gate(tmp)
        self.assertEqual(result.returncode,2)
        self.assertIn('BINARY RELEASE BLOCKED',result.stderr)
    def test_repository_decision_opens_gate_without_claiming_rights(self):
        result=subprocess.run([__import__('sys').executable,str(Path(audit.__file__)),'--release'],capture_output=True,text=True)
        self.assertEqual(result.returncode,0)
        self.assertIn('NOT independently verified',result.stdout)
        self.assertNotIn('BLOCKED',result.stdout+result.stderr)
        manifest=json.loads((Path(audit.__file__).resolve().parents[1]/audit.MANIFEST).read_text(encoding='utf-8'))
        self.assertIs(manifest['binary_release_approved'],False)
    def test_decision_must_not_claim_verified_rights_and_must_be_complete(self):
        for bad in (self.decision(rights_verified=True),self.decision(kind='verified-authorization'),self.decision(assets={}),
                    self.decision(release_tag='latest'),self.decision(statement='')):
            with tempfile.TemporaryDirectory() as tmp:
                path=Path(tmp)/audit.DECISION; path.parent.mkdir(parents=True); path.write_text(json.dumps(bad),encoding='utf-8')
                result=self.run_gate(tmp)
            self.assertEqual(result.returncode,2); self.assertIn('BINARY RELEASE BLOCKED',result.stderr)
    def test_decision_pins_the_exact_binary(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp); (root/'docs').mkdir()
            good=root/'twinembers.3dsx'; good.write_bytes(b'binary one')
            doc=self.decision(assets={'twinembers.3dsx':hashlib.sha256(b'binary one').hexdigest()})
            (root/audit.DECISION).write_text(json.dumps(doc),encoding='utf-8')
            self.assertEqual(self.run_gate(root,'--asset',str(good)).returncode,0)
            good.write_bytes(b'binary two')
            result=self.run_gate(root,'--asset',str(good))
            self.assertEqual(result.returncode,2); self.assertIn('not the binary named',result.stderr)

def conflicted(files,paths,extra_line=False):
    """The snapshot's manifest as a merge left it: a hunk where an entry's sha256 line was, on both sides a hash the file does not have."""
    doc=json.loads(files[audit.MANIFEST]); text=json.dumps(doc,indent=1)
    for name in paths:
        line='   "sha256": "%s",\n'%hashlib.sha256(files[name]).hexdigest()
        self_ours='   "sha256": "%s",\n'%('1'*64)+('   "note": "extra",\n' if extra_line else '')
        hunk='<<<<<<< HEAD\n'+self_ours+'=======\n   "sha256": "%s",\n>>>>>>> side\n'%('2'*64)
        assert line in text
        text=text.replace(line,hunk,1)
    return dict(files,**{audit.MANIFEST:text.encode()})

def repair_row(files,paths,**changes):
    row={'commit':'0'*40,'manifest_sha256':hashlib.sha256(files[audit.MANIFEST]).hexdigest(),
         'resolutions':[{'path':n,'sha256':hashlib.sha256(files[n]).hexdigest()} for n in paths],
         'decided_by':'Synthetic owner','basis':'Synthetic repair of a merge that kept its conflict markers'}
    return dict(row,**changes)

class ManifestRepair(unittest.TestCase):
    """The one repair of a historical snapshot whose manifest is not JSON: explicit, bound to the commit and the manifest's bytes, and
    every file of the snapshot is still audited."""
    FILES={'README.md':b'a\n','fix.py':b'print(1)\n','more.py':b'print(2)\n'}

    def setUp(self):
        self.good=reviewed(self.FILES)
        self.paths=['fix.py','more.py']
        self.broken=conflicted(self.good,self.paths)

    def test_a_conflicted_manifest_is_not_audited_without_a_repair(self):
        with self.assertRaises(ValueError): audit.check(self.broken)

    def test_the_repair_gives_back_a_manifest_that_is_audited_in_full(self):
        row=repair_row(self.broken,self.paths)
        files=dict(self.broken,**{audit.MANIFEST:audit.repair_manifest(self.broken,row)})
        self.assertEqual(audit.check(files),4)
        # The repaired manifest is the original one: the same entries, the real hashes.
        self.assertEqual(json.loads(files[audit.MANIFEST]),json.loads(self.good[audit.MANIFEST]))

    def test_other_files_still_have_to_prove_their_bytes(self):
        row=repair_row(self.broken,self.paths)
        files=dict(self.broken); files['README.md']=b'changed after its review\n'
        files[audit.MANIFEST]=audit.repair_manifest(files,dict(row,manifest_sha256=hashlib.sha256(files[audit.MANIFEST]).hexdigest()))
        with self.assertRaisesRegex(ValueError,'Changed without review'): audit.check(files)

    def test_the_conflicted_files_still_get_the_content_checks(self):
        for raw,windows in ((b'.incbin "game.bin"\n',None),(b'print(2)\n'.ljust(70,b' '),{b'print(2)\n'.ljust(64,b' ')})):
            files=reviewed(dict(self.FILES,**{'more.py':raw})); broken=conflicted(files,self.paths)
            fixed=dict(broken,**{audit.MANIFEST:audit.repair_manifest(broken,repair_row(broken,self.paths))})
            with self.assertRaises(ValueError): audit.check(fixed,windows=windows)

    def test_the_record_must_be_exact(self):
        row=repair_row(self.broken,self.paths)
        bad_rows=[dict(row,manifest_sha256='0'*64),                                    # not this snapshot's manifest
                  dict(row,resolutions=row['resolutions'][:1]),                         # a hunk left out
                  dict(row,resolutions=row['resolutions']+row['resolutions'][:1]),      # a hunk too many
                  dict(row,resolutions=row['resolutions'][::-1]),                       # the wrong entry for a hunk
                  dict(row,resolutions=[dict(row['resolutions'][0],sha256='3'*64)]+row['resolutions'][1:]),   # a hash the tree does not have
                  dict(row,resolutions=[dict(row['resolutions'][0],path='README.md')]+row['resolutions'][1:])]
        for bad in bad_rows:
            with self.assertRaises(ValueError,msg=str(bad)): audit.repair_manifest(self.broken,bad)

    def test_only_a_disagreement_about_one_sha256_line_is_repaired(self):
        extra=conflicted(self.good,self.paths,extra_line=True)
        with self.assertRaisesRegex(ValueError,'sha256 line'): audit.repair_manifest(extra,repair_row(extra,self.paths))
        other=dict(self.broken); other[audit.MANIFEST]=self.broken[audit.MANIFEST].replace(b'"basis"',b'"basis" ',1)
        with self.assertRaises(ValueError): audit.repair_manifest(other,repair_row(self.broken,self.paths))

    def test_a_manifest_that_parses_is_never_repaired(self):
        with self.assertRaisesRegex(ValueError,'not valid JSON'):
            audit.repair_manifest(self.good,repair_row(self.good,[],resolutions=[{'path':'fix.py','sha256':'0'*64}]))

    def history_repo(self,tmp,records,second_broken=False):
        root=Path(tmp)
        def git(*args): return audit.git(root,*args)
        git('init','-q'); git('config','user.name','Synthetic'); git('config','user.email','synthetic@example.invalid')
        def write(files):
            for name,raw in files.items():
                p=root/name; p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(raw)
        write(self.broken); git('add','.'); git('commit','-qm','merge with its conflict markers')
        first=git('rev-parse','HEAD').decode().strip()
        write(self.broken if second_broken else self.good)
        doc=json.loads(self.good[audit.MANIFEST]); doc['historical_manifest_repairs']=records(first)
        (root/audit.MANIFEST).write_text(json.dumps(doc))
        git('add','.'); git('commit','-qm','present day')
        return root,first

    def test_history_repairs_that_one_commit_and_nothing_else(self):
        with tempfile.TemporaryDirectory() as tmp:
            root,first=self.history_repo(tmp,lambda c:[repair_row(self.broken,self.paths,commit=c)])
            self.assertEqual(audit.history(root),2)

    def test_history_without_the_record_or_with_a_wrong_one_still_fails(self):
        records=[lambda c:[],
                 lambda c:[repair_row(self.broken,self.paths,commit='0'*40)],                          # not a reachable commit
                 lambda c:[repair_row(self.broken,self.paths,commit=c,manifest_sha256='0'*64)],        # other manifest bytes
                 lambda c:[repair_row(self.broken,self.paths,commit=c)]*2,                             # twice
                 lambda c:[dict(repair_row(self.broken,self.paths,commit=c),extra='x')],               # a field that is not part of the record
                 lambda c:[repair_row(self.broken,self.paths,commit=c,basis='')],                      # no basis
                 lambda c:[repair_row(self.broken,self.paths,commit=c,resolutions=[])]]                # nothing resolved
        for make in records:
            with tempfile.TemporaryDirectory() as tmp:
                root,first=self.history_repo(tmp,make)
                with self.assertRaises(ValueError): audit.history(root)

    def test_the_same_damage_in_another_commit_is_not_covered(self):
        # The record is bound to one commit: a later commit with the same broken manifest bytes is a different snapshot and fails.
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            def git(*args): return audit.git(root,*args)
            git('init','-q'); git('config','user.name','Synthetic'); git('config','user.email','synthetic@example.invalid')
            for name,raw in self.broken.items():
                p=root/name; p.parent.mkdir(parents=True,exist_ok=True); p.write_bytes(raw)
            git('add','.'); git('commit','-qm','broken one'); first=git('rev-parse','HEAD').decode().strip()
            (root/'extra.txt').write_text('another commit with the same manifest\n'); git('add','.'); git('commit','-qm','broken two')
            doc=json.loads(self.good[audit.MANIFEST]); doc['historical_manifest_repairs']=[repair_row(self.broken,self.paths,commit=first)]
            (root/audit.MANIFEST).write_text(json.dumps(doc))
            with self.assertRaises(ValueError): audit.history(root)

class MissingLicense(unittest.TestCase):
    """The owner's record for one historical manifest row that was committed without its license."""
    def repo(self,tmp,records,drop=('license',),again=False):
        root=Path(tmp); run=lambda *args: audit.git(root,*args)
        run('init','-q'); run('config','user.name','Synthetic'); run('config','user.email','synthetic@example.invalid')
        good=reviewed({'a.py':b'print(1)\n','b.py':b'print(2)\n'})
        doc=json.loads(good[audit.MANIFEST]); name=doc['files'][0]['path']
        for key in drop: del doc['files'][0][key]
        def commit(manifest,message):
            for path,raw in dict(good,**{audit.MANIFEST:manifest}).items():
                (root/path).parent.mkdir(parents=True,exist_ok=True); (root/path).write_bytes(raw)
            run('add','.'); run('commit','-qm',message); return run('rev-parse','HEAD').decode().strip()
        broken=json.dumps(doc).encode(); first=commit(broken,'row without its license')
        if again: commit(broken+b'\n','the same again')
        now=json.loads(good[audit.MANIFEST])
        now['historical_missing_licenses']=records(dict(commit=first,manifest_sha256=hashlib.sha256(broken).hexdigest(),path=name,
                                                        license='MIT',decided_by='owner',basis='synthetic'))
        commit(json.dumps(now).encode(),'present day')
        return root

    def test_the_record_covers_that_one_commit(self):
        with tempfile.TemporaryDirectory() as tmp: self.assertEqual(audit.history(self.repo(tmp,lambda r:[r])),2)

    def test_anything_else_still_fails(self):
        for records in (lambda r:[],lambda r:[r,r],lambda r:[dict(r,commit='0'*40)],lambda r:[dict(r,manifest_sha256='0'*64)],
                        lambda r:[dict(r,path='other.py')],lambda r:[dict(r,basis='')],lambda r:[dict(r,extra='x')]):
            with tempfile.TemporaryDirectory() as tmp, self.assertRaises(ValueError): audit.history(self.repo(tmp,records))
        for options in (dict(drop=()),dict(drop=('license','credit')),dict(again=True)):
            with tempfile.TemporaryDirectory() as tmp, self.assertRaises(ValueError): audit.history(self.repo(tmp,lambda r:[r],**options))

class HistoryScope(unittest.TestCase):
    def test_another_branch_fails_only_in_its_own_history_and_once_merged(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=MissingLicense().repo(tmp,lambda r:[r]); run=lambda *args: audit.git(root,*args)
            main=run('rev-parse','--abbrev-ref','HEAD').decode().strip()
            run('checkout','-qb','prototype'); (root/'unreviewed.py').write_text('x=1\n'); run('add','.'); run('commit','-qm','unreviewed')
            with self.assertRaises(ValueError): audit.history(root)
            run('rm','-q','unreviewed.py'); run('commit','-qm','removed again')
            with self.assertRaises(ValueError): audit.history(root)
            run('checkout','-q',main); self.assertEqual(audit.history(root),2)
            run('merge','-q','--no-ff','-m','merge','prototype')
            with self.assertRaises(ValueError): audit.history(root)

if __name__=='__main__': unittest.main()
