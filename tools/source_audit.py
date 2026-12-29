"""Reviewed source and full-history gate; binary publication remains blocked."""
import argparse, hashlib, json, re, subprocess, sys
from pathlib import Path, PurePosixPath

ROOT=Path(__file__).resolve().parents[1]
MANIFEST='docs/review-manifest.json'
LIMIT=256*1024
MANIFEST_LIMIT=2*1024*1024
REFERENCE='96f95e015af9f5f38e4a8aefca7cab29a78b030d'
EXTENSIONS={'.c','.h','.py','.md','.txt','.json','.toml','.lock','.yml'}
NAMES={'Makefile','.gitignore','.gitattributes'}
# README images: only directly in docs/media, only these formats, each a single
# well-formed image with nothing appended, hashed byte for byte in the manifest.
MEDIA_DIR='docs/media'
MEDIA_LIMIT=1024*1024
MEDIA_EXTENSIONS={'.png','.jpg','.jpeg','.webp'}
# The web Builder's static page (GitHub Pages): text only, directly in web/, checked as source.
WEB_DIR='web'
WEB_EXTENSIONS={'.html','.css','.js','.unistore'}
FORBIDDEN={'assets','intro_native','graphics','sound','romfs','upstream','build','work','dist','.git','__pycache__','node_modules','.codex','.agents'}

def git(root,*args):
    return subprocess.check_output(['git','-C',str(root),*args])

def is_media(name):
    p=PurePosixPath(name)
    return str(p.parent)==MEDIA_DIR and p.suffix in MEDIA_EXTENSIONS

def is_web(name):
    p=PurePosixPath(name)
    return str(p.parent)==WEB_DIR and p.suffix in WEB_EXTENSIONS

def size_limit(name):
    return MANIFEST_LIMIT if name==MANIFEST else MEDIA_LIMIT if is_media(name) else LIMIT

def validate_name(name):
    p=PurePosixPath(name)
    if p.is_absolute() or '..' in p.parts or '\\' in name or ':' in name or any(x.lower() in FORBIDDEN for x in p.parts):
        raise ValueError(f'Forbidden source path: {name}')
    if p.name not in NAMES and p.suffix not in EXTENSIONS and not is_media(name) and not is_web(name):
        raise ValueError(f'Unapproved source file type: {name}')

def check_media(name,raw):
    """One complete PNG, JPEG or WebP image: right signature, and the file ends
    where the image ends, so no other data can ride along after it."""
    suffix=PurePosixPath(name).suffix
    if suffix=='.png':
        if not raw.startswith(b'\x89PNG\r\n\x1a\n'): raise ValueError(f'Not a PNG image: {name}')
        pos=8
        while True:
            if pos+12>len(raw): raise ValueError(f'Truncated PNG image: {name}')
            length=int.from_bytes(raw[pos:pos+4],'big'); kind=raw[pos+4:pos+8]
            pos+=12+length
            if kind==b'IEND': break
        valid=pos==len(raw)
    elif suffix in ('.jpg','.jpeg'):
        valid=raw.startswith(b'\xff\xd8\xff') and raw.endswith(b'\xff\xd9')
    else:
        valid=raw[:4]==b'RIFF' and raw[8:12]==b'WEBP' and int.from_bytes(raw[4:8],'little')+8==len(raw)
    if not valid: raise ValueError(f'Malformed image or data after it: {name}')

def check(files,modes=None,windows=None,supplements=()):
    doc=json.loads(files[MANIFEST])
    if doc.get('schema')!=1 or doc.get('technical_reference')!=REFERENCE or doc.get('binary_release_approved') is not False:
        raise ValueError('Unapproved reference or release policy')
    entries={}
    for row in doc['files']:
        name=row['path']
        if name in entries or name==MANIFEST or row.get('review_status')!='reviewed':
            raise ValueError('Duplicate or unreviewed manifest entry')
        if not all(row.get(k) for k in ('credit','license','basis')) or not re.fullmatch('[0-9a-f]{64}',row.get('sha256','')):
            raise ValueError('Incomplete provenance record')
        entries[name]=row
    # Retrospective review only supplies a missing record, never replaces a
    # historical review or changes the snapshot's bytes/policy. All ordinary
    # content, path, mode, size and optional ROM checks below still apply.
    # A superseding review names the exact stale hash the snapshot's own record
    # holds; it repairs only a record that does not prove that snapshot's bytes.
    for row in supplements:
        name=row['path']
        if name==MANIFEST or name not in files:
            raise ValueError('Historical review must supply an absent record')
        if 'supersedes' in row:
            raw=files[name]; canonical=raw.replace(b'\r\n',b'\n')
            # A README image is proven only by its exact bytes: a record of its
            # line-ending-normalized bytes is stale, as the image check says.
            proven={hashlib.sha256(raw).hexdigest()} if is_media(name) else \
                {hashlib.sha256(x).hexdigest() for x in (raw,canonical,canonical.replace(b'\n',b'\r\n'))}
            if name not in entries or entries[name]['sha256']!=row['supersedes'] or row['supersedes'] in proven:
                raise ValueError('Superseding review must name a stale record')
        elif name in entries:
            raise ValueError('Historical review must supply an absent record')
        if row.get('review_status')!='reviewed' or not all(row.get(k) for k in ('credit','license','basis')):
            raise ValueError('Incomplete historical provenance')
        if not re.fullmatch('[0-9a-f]{64}',row.get('sha256','')):
            raise ValueError('Invalid historical review hash')
        if hashlib.sha256(files[name]).hexdigest()!=row['sha256']:
            raise ValueError('Historical review requires exact blob bytes')
        entries[name]=row
    if set(files)!=set(entries)|{MANIFEST}:
        raise ValueError('Unreviewed or missing files: '+str(sorted(set(files)^(set(entries)|{MANIFEST}))))
    for name,raw in files.items():
        validate_name(name)
        # Governance metadata grows with the reviewed file inventory. Its
        # bound is separate; every source file keeps the original 256 KiB cap.
        if is_media(name):
            if len(raw)>MEDIA_LIMIT: raise ValueError(f'Oversized image: {name}')
            check_media(name,raw)
            if modes and modes.get(name)!='100644': raise ValueError(f'Non-source Git mode: {name}')
            if hashlib.sha256(raw).hexdigest()!=entries[name]['sha256']: raise ValueError(f'Changed without review: {name}')
            if windows and any(raw[n:n+64] in windows for n in range(len(raw)-63)):
                raise ValueError(f'Exact ROM fragment: {name}')
            continue
        limit=MANIFEST_LIMIT if name==MANIFEST else LIMIT
        if len(raw)>limit or b'\0' in raw: raise ValueError(f'Binary or oversized file: {name}')
        text=raw.decode('utf-8')
        if re.search(r'[0-9a-fA-F]{512,}|data:(?:image|audio)/[^;]+;base64,|["\'][A-Za-z0-9+/]{512,}={0,2}["\']',text):
            raise ValueError(f'Encoded payload: {name}')
        if re.search(r'^\s*\.incbin\s+["\']|^\s*(?:static\s+)?(?:const\s+)?(?:u8|u16|u32|uint8_t|uint16_t|uint32_t)\b[^;\n]*=\s*INCBIN_',text,re.M):
            raise ValueError(f'Embedded payload directive: {name}')
        if modes and modes.get(name)!='100644': raise ValueError(f'Non-source Git mode: {name}')
        if name!=MANIFEST:
            # Git's text/eol=lf rule normalizes reviewed Windows files on add.
            # Canonical LF is the current manifest format. Older reviewed
            # snapshots may record CRLF bytes; prove that exact equivalence,
            # never ignore a content difference or permit arbitrary whitespace.
            canonical=raw.replace(b'\r\n',b'\n')
            expected=entries[name]['sha256']
            valid=hashlib.sha256(canonical).hexdigest()==expected
            if doc.get('hash_policy') is None:
                valid=valid or hashlib.sha256(canonical.replace(b'\n',b'\r\n')).hexdigest()==expected
            if not valid: raise ValueError(f'Changed without review: {name}')
        if windows and any(raw[n:n+64] in windows for n in range(len(raw)-63)):
            raise ValueError(f'Exact ROM fragment: {name}')
    return len(files)

BLOBS={}   # (repository, blob id) -> [size, bytes or None]: a file that did not change is read once for the whole history

def blob_data(root,blob,name,excluded):
    key=(str(root),blob)
    if key not in BLOBS: BLOBS[key]=[int(git(root,'cat-file','-s',blob)),None]
    entry=BLOBS[key]
    if entry[0]>size_limit(name) and name not in excluded: raise ValueError('Oversized historical blob')   # refused before it is read
    if entry[1] is None: entry[1]=git(root,'cat-file','blob',blob)
    return entry[1]

def snapshot(root,commit=None,excluded=()):
    files,modes={},{}
    if commit:
        for record in git(root,'ls-tree','-rz',commit).split(b'\0'):
            if not record: continue
            metadata,path=record.split(b'\t',1)
            mode,kind,blob=metadata.decode().split()
            if kind!='blob': raise ValueError('Non-source Git object')
            name=path.decode(); validate_name(name)
            files[name]=blob_data(root,blob,name,excluded); modes[name]=mode
    else:
        for record in git(root,'ls-files','--stage','-z').split(b'\0'):
            if not record: continue
            metadata,path=record.split(b'\t',1)
            mode,blob,stage=metadata.decode().split()
            if stage!='0': raise ValueError('Unresolved index conflict')
            modes[path.decode()]=mode
        names=set(modes)|{x.decode() for x in git(root,'ls-files','--others','--exclude-standard','-z').split(b'\0') if x}
        for name in names:
            validate_name(name); path=root/name
            if path.is_symlink() or root.resolve() not in path.resolve().parents: raise ValueError('Source path escapes checkout')
            files[name]=path.read_bytes(); modes.setdefault(name,'100644')
    return files,modes

CONFLICT=re.compile(r'<<<<<<< [^\n]*\n(.*?)=======\n(.*?)>>>>>>> [^\n]*\n',re.S)
SHA_LINE=re.compile(r'^( *)"sha256": "([0-9a-f]{64})"(,?)\n$')

def repair_manifest(files,row):
    """The one repair of a historical snapshot whose manifest is not JSON: a merge that was committed with its conflict markers.

    It is explicit and bound: the record names the commit and the SHA-256 of that snapshot's exact manifest bytes, and for every conflict hunk
    the path of the entry it sits in and the SHA-256 that entry takes. Each hunk must be a plain disagreement about one `"sha256"` line (both
    sides have one), the entry's path must be the one named, and the hash named must be the real SHA-256 of that path's bytes in the snapshot's
    own Git tree (LF-normalised text, exact bytes for images): the record can never state a hash the tree does not have. Nothing else changes:
    the repaired manifest then goes through check() like any other, so every file of the snapshot is still audited (path, type, mode, size,
    payload patterns, ROM windows) and every other entry still has to prove its bytes. The four entries of a hunk are accepted on those
    content checks only; no review of those exact bytes is claimed. A manifest that already parses is never repaired."""
    raw=files[MANIFEST]
    if hashlib.sha256(raw).hexdigest()!=row['manifest_sha256']: raise ValueError('Manifest repair does not match this snapshot')
    try: json.loads(raw)
    except ValueError: pass
    else: raise ValueError('Manifest repair applies only to a manifest that is not valid JSON')
    text=raw.decode('utf-8'); hunks=list(CONFLICT.finditer(text)); done=[]; last=0
    if len(hunks)!=len(row['resolutions']): raise ValueError('Manifest repair must resolve every conflict, and only those')
    for hunk,res in zip(hunks,row['resolutions']):
        paths=re.findall(r'"path": "([^"]+)"',text[:hunk.start()])
        name=res['path']
        if not paths or paths[-1]!=name or name not in files or name==MANIFEST: raise ValueError('Manifest repair names the wrong entry')
        ours=SHA_LINE.match(hunk.group(1)); theirs=[l for l in hunk.group(2).splitlines() if l.lstrip().startswith('"sha256":')]
        if not ours or len(theirs)!=1: raise ValueError('Manifest repair covers only a disagreement about a sha256 line')
        data=files[name]
        real=hashlib.sha256(data if is_media(name) else data.replace(b'\r\n',b'\n')).hexdigest()
        if res['sha256']!=real or not re.fullmatch('[0-9a-f]{64}',real): raise ValueError('Manifest repair hash is not the hash of the tree')
        done.append(text[last:hunk.start()]+ours.group(1)+'"sha256": "'+real+'"'+ours.group(3)+'\n'); last=hunk.end()
    repaired=''.join(done)+text[last:]
    if re.search(r'^(<<<<<<<|=======|>>>>>>>)',repaired,re.M): raise ValueError('Manifest repair left a conflict marker')
    json.loads(repaired)
    return repaired.encode('utf-8')

def complete_license(files,row):
    """The one completion of a historical manifest row that was committed without its `license` field (corrected in the next commit).

    Bound like repair_manifest: the record names the commit and the SHA-256 of that snapshot's exact manifest bytes, and one path. That
    row must be there once and lack only its license; the license is added and nothing else changes, so the row's own hash still has
    to prove the file's bytes in check(), as every other row's does."""
    raw=files[MANIFEST]
    if hashlib.sha256(raw).hexdigest()!=row['manifest_sha256']: raise ValueError('License record does not match this snapshot')
    doc=json.loads(raw)
    rows=[r for r in doc['files'] if r.get('path')==row['path']]
    if len(rows)!=1 or set(rows[0])!={'path','sha256','review_status','credit','basis'}:
        raise ValueError('License record is only for a row that lacks just its license')
    rows[0]['license']=row['license']
    return json.dumps(doc).encode('utf-8')

def history(root,windows=None):
    """Audits every commit the checked-out one descends from. Other branches are audited by their own push, so an unreviewed commit
    on one of them fails there and not in every other branch; it cannot be merged without entering this history."""
    if git(root,'rev-parse','--is-shallow-repository').strip()!=b'false': raise ValueError('Full history required')
    commits=git(root,'rev-list','HEAD').decode().splitlines()
    if not commits: raise ValueError('No committed history')
    current,modes=snapshot(root)
    check(current,modes,windows)
    reviews=json.loads(current[MANIFEST]).get('historical_reviews',[])
    by_commit={}; seen=set()
    for row in reviews:
        commit=row.get('commit',''); name=row.get('path','')
        if not re.fullmatch('[0-9a-f]{40}',commit) or commit not in commits:
            raise ValueError('Historical review must name a reachable full commit')
        if (commit,name) in seen: raise ValueError('Duplicate historical review')
        seen.add((commit,name)); by_commit.setdefault(commit,[]).append(row)
    # An owner exclusion takes one exact image out of one historical snapshot:
    # a README image that was committed without review and removed again. It
    # must be an image in docs/media, gone from the current tree, still a
    # single well-formed image with no ROM fragment, and named by its exact
    # SHA-256. Every other file in that snapshot is checked as usual.
    excluded={}; seen=set()
    for row in json.loads(current[MANIFEST]).get('historical_exclusions',[]):
        commit=row.get('commit',''); name=row.get('path','')
        if not re.fullmatch('[0-9a-f]{40}',commit) or commit not in commits:
            raise ValueError('Historical exclusion must name a reachable full commit')
        if (commit,name) in seen: raise ValueError('Duplicate historical exclusion')
        if not is_media(name) or name in current: raise ValueError('Historical exclusion is only for a removed README image')
        if not re.fullmatch('[0-9a-f]{64}',row.get('sha256','')) or not row.get('basis'):
            raise ValueError('Incomplete historical exclusion')
        seen.add((commit,name)); excluded.setdefault(commit,{})[name]=row['sha256']
    # A manifest repair is the owner's record for one snapshot whose manifest is not JSON (see repair_manifest): reachable commit, the exact
    # manifest bytes, the named hash of every conflicted entry. At most one per commit, nothing else accepted in a record.
    repairs={}
    for row in json.loads(current[MANIFEST]).get('historical_manifest_repairs',[]):
        commit=row.get('commit','')
        if set(row)!={'commit','manifest_sha256','resolutions','decided_by','basis'}:
            raise ValueError('Incomplete manifest repair')
        if not re.fullmatch('[0-9a-f]{40}',commit) or commit not in commits:
            raise ValueError('Manifest repair must name a reachable full commit')
        if commit in repairs: raise ValueError('Duplicate manifest repair')
        if not re.fullmatch('[0-9a-f]{64}',row['manifest_sha256']) or not row['decided_by'] or not row['basis']:
            raise ValueError('Incomplete manifest repair')
        res=row['resolutions']
        if not isinstance(res,list) or not res or not all(isinstance(r,dict) and set(r)=={'path','sha256'} for r in res):
            raise ValueError('Incomplete manifest repair')
        repairs[commit]=row
    # The owner's record for one historical row without its license (see complete_license): same binding, at most one per commit.
    licenses={}
    for row in json.loads(current[MANIFEST]).get('historical_missing_licenses',[]):
        commit=row.get('commit','')
        if set(row)!={'commit','manifest_sha256','path','license','decided_by','basis'} or not all(isinstance(v,str) and v for v in row.values()):
            raise ValueError('Incomplete license record')
        if not re.fullmatch('[0-9a-f]{40}',commit) or commit not in commits:
            raise ValueError('License record must name a reachable full commit')
        if commit in licenses: raise ValueError('Duplicate license record')
        licenses[commit]=row
    for commit in commits:
        files,modes=snapshot(root,commit,excluded.get(commit,{}))
        if commit in repairs: files[MANIFEST]=repair_manifest(files,repairs[commit])
        if commit in licenses: files[MANIFEST]=complete_license(files,licenses[commit])
        for name,digest in excluded.get(commit,{}).items():
            raw=files.pop(name,None); modes.pop(name,None)
            if raw is None or hashlib.sha256(raw).hexdigest()!=digest:
                raise ValueError('Historical exclusion requires exact blob bytes')
            check_media(name,raw)
            if windows and any(raw[n:n+64] in windows for n in range(len(raw)-63)):
                raise ValueError(f'Exact ROM fragment: {name}')
        check(files,modes,windows,supplements=by_commit.get(commit,()))
    return len(commits)

DECISION='docs/release-decision.json'
DECISION_KEYS={'schema','kind','decided_by','date','release_tag','rights_verified','third_party_authorization','statement','assets'}

def release_gate(root,assets=()):
    """Binary publication gate. Returns (exit status, message).

    Open only when the owner's recorded decision names the exact binaries by SHA-256. The decision is an
    owner risk acceptance: it never states or implies that third-party rights are verified, and
    `binary_release_approved` stays false because that flag is reserved for verified clearance."""
    path=root/DECISION
    if not path.is_file():
        return 2,'BINARY RELEASE BLOCKED: no owner release decision (docs/release-decision.json); binary audit, ROM scan, linked licenses and hardware acceptance not approved'
    try:
        doc=json.loads(path.read_text(encoding='utf-8'))
        if set(doc)!=DECISION_KEYS or doc['schema']!=1 or doc['kind']!='owner-risk-acceptance':
            raise ValueError('unexpected fields or kind')
        if doc['rights_verified'] is not False:
            raise ValueError('an owner decision may not claim verified rights')
        if not all(isinstance(doc[k],str) and doc[k] for k in ('decided_by','date','release_tag','third_party_authorization','statement')):
            raise ValueError('incomplete decision')
        if not re.fullmatch(r'v\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?',doc['release_tag']):
            raise ValueError('invalid release tag')
        listed=doc['assets']
        if not isinstance(listed,dict) or not listed or not all(re.fullmatch('[0-9a-f]{64}',h) for h in listed.values()):
            raise ValueError('assets must map file names to SHA-256 hashes')
        for asset in assets:
            digest=hashlib.sha256(Path(asset).read_bytes()).hexdigest()
            if listed.get(Path(asset).name)!=digest:
                raise ValueError(f'{Path(asset).name} is not the binary named in the decision')
    except (ValueError,KeyError,OSError,UnicodeError) as exc:
        return 2,f'BINARY RELEASE BLOCKED: invalid owner release decision: {exc}'
    return 0,(f"RELEASE ALLOWED BY OWNER DECISION ({doc['kind']}, {doc['decided_by']}, {doc['date']}, {doc['release_tag']}): "
              'third-party rights are NOT independently verified; this is not a clearance')

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--root',type=Path,default=ROOT)
    ap.add_argument('--history',action='store_true')
    ap.add_argument('--release',action='store_true')
    ap.add_argument('--asset',type=Path,action='append',default=[],help='with --release: a binary that must match the owner decision')
    ap.add_argument('--rom',type=Path,help='optional own-ROM scan; never uploaded')
    args=ap.parse_args()
    if args.release:
        status,message=release_gate(args.root,args.asset)
        print(message,file=sys.stderr if status else sys.stdout)
        return status
    windows=None
    if args.rom:
        sys.path.insert(0,str(ROOT/'builder'))
        from firered3ds_builder.rom import load_rom
        raw=load_rom(args.rom).data
        windows={raw[n:n+64] for n in range(0,len(raw)-63,64) if len(set(raw[n:n+64]))>4}
    files,modes=snapshot(args.root)
    result={'reviewed_files':check(files,modes,windows),'binary_release_approved':False,'rom_scan':windows is not None}
    if args.history: result['audited_commits']=history(args.root,windows)
    print(json.dumps(result,indent=2))
    return 0

if __name__=='__main__':
    try: sys.exit(main())
    except (ValueError,KeyError,OSError,UnicodeError,subprocess.CalledProcessError) as exc: sys.exit(f'source audit: {exc}')
