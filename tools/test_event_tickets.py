"""The tickets to Navel Rock and Birth Island after the League (recipe 0381): the patched overworld.c's own two functions, run on a computer.

Needs a workspace made by tools/bootstrap.py: TEXT_TREE or RNG_TEST_TREE, else build/upstream; skipped without one.
"""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class EventTickets(unittest.TestCase):
    def test_production_code(self):
        tree = Path(os.environ.get('TEXT_TREE') or os.environ.get('RNG_TEST_TREE') or ROOT / 'build/upstream').resolve()
        if not (tree / 'src/overworld.c').is_file():
            self.skipTest('needs a bootstrapped, patched workspace')
        game = (tree / 'src/overworld.c').read_text(encoding='utf-8')
        self.assertEqual(game.count('    GiveEventTicketsAfterLeague();\n'), 2, 'asked on a warp and on a walked map change')
        code = game[game.index('static void GiveEventTicket('):]
        code = code[:code.index('#endif')]
        source = (ROOT / '3ds_port/tests/event_tickets_test.c').read_text(encoding='utf-8')
        with tempfile.TemporaryDirectory() as tmp:
            c, exe = Path(tmp) / 'tickets.c', Path(tmp) / ('tickets.exe' if os.name == 'nt' else 'tickets')
            c.write_text(source.replace('/* PRODUCTION */', code), encoding='utf-8')
            subprocess.run([os.environ.get('CC', 'gcc'), '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', str(c), '-o', str(exe)], check=True)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout)
            self.assertIn('PASS event tickets', run.stdout)


if __name__ == '__main__':
    unittest.main()
