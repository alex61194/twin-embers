"""The receptionist's note on the lower screen goes away with her message box, and a menu or a list under it keeps its rows (3ds_port/tests/receptionist_note_test.c).

Needs a workspace made by tools/bootstrap.py: NOTE_TREE or RNG_TEST_TREE, else build/upstream; skipped without one.
"""
import os
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def function(text, name):
    return re.search(r'^[a-z][^\n;]*\b' + name + r'\([^;{]*\)\n\{.*?^\}\n', text, re.S | re.M).group(0)


class ReceptionistNote(unittest.TestCase):
    def test_production_note(self):
        tree = Path(os.environ.get('NOTE_TREE') or os.environ.get('RNG_TEST_TREE') or ROOT / 'build/upstream').resolve()
        if not (tree / 'src/union_room.c').is_file():
            self.skipTest('needs a bootstrapped, patched workspace')
        room, box, bg, menu = ((tree / 'src' / n).read_text(encoding='utf-8') for n in ('union_room.c', 'new_menu_helpers.c', 'bg.c', 'menu.c'))
        strings = (tree / 'src/string_util.c').read_text(encoding='utf-8')
        with tempfile.TemporaryDirectory() as tmp:
            parts = re.findall(r'^#define (?:DLG|STD)_WINDOW_\w+ \w+\n', box, re.M)
            parts.append(function(bg, 'CopyTileMapEntry'))
            parts.append(function(strings, 'GetExtCtrlCodeLength'))
            parts += [function(box, n) for n in ('WindowFunc_DrawDialogueFrame', 'WindowFunc_ClearDialogWindowAndFrame', 'DrawDialogueFrame',
                                                 'ClearDialogWindowAndFrame')]
            start = room.index('#define CTR_UNION_MSG_LEN')
            parts.append(room[start:room.index('\n#endif', start) + 1])
            script = (tree / 'src/scrcmd.c').read_text(encoding='utf-8')
            start = script.index('static u32 sCtrButtonWaitFrame;')
            parts.append(script[start:script.index('#endif', start)])
            start = menu.index('static s16 sCtrMenuAsk = -1;')
            parts.append(menu[start:menu.index('#define CTR_MENU_TAKE_ASK()', start)])
            (Path(tmp) / 'receptionist_note.inc').write_text(''.join(parts), encoding='utf-8')
            (Path(tmp) / 'constants').mkdir()
            (Path(tmp) / 'constants/map_event_ids.h').write_text('')     # made by the game's build; nothing here uses it
            exe = Path(tmp) / ('note.exe' if os.name == 'nt' else 'note')
            subprocess.run([os.environ.get('CC', 'gcc'), '-std=gnu11', '-O2', '-fsigned-char', '-ffunction-sections', '-Wl,--gc-sections',
                            '-DPLATFORM_3DS', '-DMODERN=1', '-DFIRERED', '-DENGLISH', '-DREVISION=0', '-DNDEBUG', '-I', tmp,
                            '-iquote', str(ROOT / '3ds_port/include'), '-iquote', str(tree / 'include'), '-iquote', str(tree),
                            str(ROOT / '3ds_port/tests/receptionist_note_test.c'), '-o', str(exe)], check=True)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout)
            self.assertIn('PASS receptionist note', run.stdout)


if __name__ == '__main__':
    unittest.main()
