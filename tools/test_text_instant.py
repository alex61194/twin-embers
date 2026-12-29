"""TEXT SPEED's Instant (recipe 0380) in the game's own text printer (3ds_port/tests/text_instant_test.c).

Needs a workspace made by tools/bootstrap.py: TEXT_TREE or RNG_TEST_TREE, else build/upstream; skipped without one.
"""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class TextInstant(unittest.TestCase):
    def test_production_printer(self):
        tree = Path(os.environ.get('TEXT_TREE') or os.environ.get('RNG_TEST_TREE') or ROOT / 'build/upstream').resolve()
        if not (tree / 'src/text_printer.c').is_file():
            self.skipTest('needs a bootstrapped, patched workspace')
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / ('text.exe' if os.name == 'nt' else 'text')
            subprocess.run([os.environ.get('CC', 'gcc'), '-std=gnu11', '-O2', '-fsigned-char', '-ffunction-sections', '-Wl,--gc-sections',
                            '-DPLATFORM_3DS', '-DMODERN=1', '-DFIRERED', '-DENGLISH', '-DREVISION=0', '-DNDEBUG',
                            '-iquote', str(ROOT / '3ds_port/include'), '-iquote', str(tree / 'include'), '-iquote', str(tree),
                            str(ROOT / '3ds_port/tests/text_instant_test.c'), '-o', str(exe)], check=True)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout)
            self.assertIn('PASS instant text', run.stdout)


if __name__ == '__main__':
    unittest.main()
