"""Every choice the field's scripts can ask for reaches the lower screen whole (3ds_port/tests/field_choices_test.c).

All the multichoice, grid and YES/NO calls of data/, the PC's, the shop's and the ferry's menus are set up by the game's own script_menu.c
and menu.c; their rows must be there on every frame, with every letter, and fit their pills.

Needs a workspace made by tools/bootstrap.py: CHOICES_TREE or RNG_TEST_TREE, else build/upstream; skipped without one. The texts are the
English ones of the workspace; CHOICES_TEXTS names a JSON file {symbol: hex bytes} with those of another language, and PT_PREVIEW_WIDTHS a
file of 256 letter widths (both come from a ROM and stay out of the repository).
"""
import json
import os
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def charmap(tree):
    chars, names = {}, {}
    for line in (tree / 'charmap.txt').read_text(encoding='utf-8').splitlines():
        m = re.match(r"^(?:'(\\?.)'|(\w+))\s*=\s*((?:[0-9A-Fa-f]{2}\s*)+)", line)
        if m:
            (names if m[2] else chars)[m[2] or m[1].replace("\\'", "'")] = bytes.fromhex(m[3])
    return chars, names


def encode(text, chars, names):
    out, i = b'', 0
    while i < len(text):
        if text[i] == '{':
            end = text.index('}', i)
            for word in text[i + 1:end].split():
                out += bytes([int(word, 16 if word.startswith('0x') else 10)]) if word[0].isdigit() else names[word]
            i = end + 1
        elif text[i] == '\\':
            out += chars['\\' + text[i + 1]]
            i += 2
        else:
            out += chars[text[i]]
            i += 1
    return out + b'\xff'


def function(text, name):
    return re.search(r'^[a-z][^\n;]*\b' + name + r'\([^;{]*\)\n\{.*?^\}\n', text, re.S | re.M).group(0)


class FieldChoices(unittest.TestCase):
    def test_every_choice(self):
        tree = Path(os.environ.get('CHOICES_TREE') or os.environ.get('RNG_TEST_TREE') or ROOT / 'build/upstream').resolve()
        if not (tree / 'src/script_menu.c').is_file():
            self.skipTest('needs a bootstrapped, patched workspace')
        read = lambda name: (tree / name).read_text(encoding='utf-8')
        chars, names = charmap(tree)
        texts = {}
        for m in re.finditer(r'^(?:ALIGNED\(4\) )?const u8 (\w+)\[\] = _\("((?:[^"\\]|\\.)*)"\);', read('src/strings.c'), re.M):
            texts[m[1]] = encode(m[2], chars, names)
        for name in re.findall(r'\bCableClub_Text_\w+', read('src/script_menu.c')):
            texts[name] = b'\xff'
        if os.environ.get('CHOICES_TEXTS'):
            other = json.loads(Path(os.environ['CHOICES_TEXTS']).read_text())
            texts.update({k: bytes.fromhex(v) for k, v in other.items() if k in texts})
        menu = read('src/script_menu.c')
        # the lists of FireRed: the #if branches of the other version and of revision 10 left out
        menu_us = re.sub(r'#if REVISION.*?#else\n(.*?)#endif\n', r'\1', menu, flags=re.S)
        menu_us = re.sub(r'#if defined\(FIRERED\)\n(.*?)#elif.*?#endif\n', r'\1', menu_us, flags=re.S)
        lists = {m[1]: re.findall(r'\{\s*(\w+)\s*\}', m[2]) for m in re.finditer(r'(sMultichoiceList_\w+)\[\] = \{(.*?)\n\};', menu_us, re.S)}
        ids = dict(re.findall(r'\[(MULTICHOICE_\w+)\]\s*=\s*MULTICHOICE\((\w+)\)', menu))
        calls, seen = [], set()

        def call(what, kind, left=0, top=0, id='0', extra='0', rows=0, words=()):
            calls.append('{"%s", %d, %s, %s, %s, %s, %d, {%s}},' % (what, kind, left, top, id, extra, rows, ', '.join(words) or 'NULL'))

        for path in sorted((tree / 'data').rglob('*.inc')) + [tree / 'data/event_scripts.s']:
            for op, args in re.findall(r'^\s*(multichoice\w*)\s+(.+)$', path.read_text(encoding='utf-8'), re.M):
                a = [x.strip() for x in args.split('@')[0].split(',')]
                if (op, *a[:4]) in seen or a[2] not in ids:
                    continue
                seen.add((op, *a[:4]))
                if op == 'multichoicegrid':
                    call(a[2], 1, a[0], a[1], a[2], a[3], words=lists[ids[a[2]]])
                else:
                    call(a[2], 0, a[0], a[1], a[2], words=lists[ids[a[2]]])
        self.assertGreater(len(calls), 45)
        for name in sorted(ids):                                   # the lists no script asks for by name (the link's, the unused ones)
            if not any(name in s for s in seen) and not any(texts[w] == b'\xff' for w in lists[ids[name]]):   # one with a blank row stays above
                call(name, 0, 0, 0, name, words=lists[ids[name]])
        call('YES/NO', 2, 20, 8, rows=2)
        for state, rows in enumerate((3, 4, 5, 5)):
            call('PC %d' % state, 3, extra=str(state), rows=rows)
        for start in range(8):
            for page in (0, 1):
                call('ferry from %d, page %d' % (start, page), 4, id=str(start), extra=str(page), rows=5 if page else 6)
        for file, table in (('player_pc.c', 'sMenuActions_TopMenu'), ('player_pc.c', 'sMenuActions_ItemPc'), ('player_pc.c', 'sMenuActions_MailSubmenu'),
                            ('shop.c', 'sShopMenuActions_BuySellQuit'), ('pokemon_storage_system_menu.c', 'sMainMenuTexts')):
            body = re.search(table + r'\[\w*\]\s*=\s*\{(.*?)\n\};', read('src/' + file), re.S).group(1)
            rows = re.findall(r'^\s*(?:\[\w+\]\s*=\s*)?\{\s*(?:\.\w+ = )?(g\w*Text_\w+)', body, re.M)
            self.assertGreater(len(rows), 1, table)
            call(table, 5, words=rows)
        battle = read('src/battle_controller_player.c')
        parts = [function(battle, 'CtrBattleChar'), function(battle, 'CtrBattleMark'), function(battle, 'CtrBattleText')]
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            (tmp / 'constants').mkdir()
            (tmp / 'constants/map_event_ids.h').write_text('')     # made by the game's build; nothing here uses it
            (tmp / 'constants/map_groups.h').write_text('')
            (tmp / 'constants/layouts.h').write_text('')
            (tmp / 'field_choices.inc').write_text('#include "string_util.h"\n#include "characters.h"\n' + function(read('src/string_util.c'), 'GetExtCtrlCodeLength') + ''.join(parts), encoding='utf-8')
            (tmp / 'calls.inc').write_text('#include "strings.h"\nstatic const struct Call sCalls[] = {\n%s\n};\n' % '\n'.join(calls))
            (tmp / 'texts.c').write_text(''.join('const unsigned char %s[] = {%s};\n' % (n, ','.join(map(str, t))) for n, t in texts.items()))
            (tmp / 'script_menu.c').write_text(re.sub(r'INCBIN_U16\([^)]*\)', '{0}', menu), encoding='utf-8')
            cc = os.environ.get('CC', 'gcc')
            game = [cc, '-c', '-std=gnu11', '-O1', '-w', '-fsigned-char', '-ffunction-sections', '-fdata-sections', '-DPLATFORM_3DS', '-DMODERN=1', '-DFIRERED',
                    '-DENGLISH', '-DREVISION=0', '-DNDEBUG', '-I', str(tmp), '-iquote', str(tree / '3ds_port/include'), '-iquote', str(tree / 'include'), '-iquote', str(tree)]
            tests = ROOT / '3ds_port/tests'
            subprocess.run(game + [str(tests / 'field_choices_test.c'), '-o', str(tmp / 'test.o')], check=True)
            subprocess.run(game + [str(tmp / 'script_menu.c'), '-o', str(tmp / 'script_menu.o')], check=True)
            subprocess.run([cc, '-c', '-w', str(tmp / 'texts.c'), '-o', str(tmp / 'texts.o')], check=True)
            subprocess.run([cc, '-c', '-std=c11', '-O1', '-w', '-Dmain=render_main', '-ffunction-sections', '-fdata-sections', '-I' + str(ROOT / '3ds_port/include'),
                            '-I' + str(ROOT / '3ds_port/src'), str(tests / 'field_choices_view.c'), '-o', str(tmp / 'view.o')], check=True)
            exe = tmp / ('choices.exe' if os.name == 'nt' else 'choices')
            subprocess.run([cc, '-Wl,--gc-sections'] + (['-Wl,--warn-unresolved-symbols', '-no-pie']) + [str(tmp / n) for n in ('test.o', 'script_menu.o', 'texts.o', 'view.o')]
                           + ['-o', str(exe)], check=True)
            run = subprocess.run([str(exe)], capture_output=True)
            out = run.stdout.decode('latin-1')
            if os.environ.get('CHOICES_SHOW'):
                print(out)
            self.assertEqual(run.returncode, 0, out[-6000:])
            self.assertIn('PASS field choices', out)


if __name__ == '__main__':
    unittest.main()
