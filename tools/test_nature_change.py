"""The nature change of CENTER SERVICES and NATURE MINT (recipe 0480): the patched pokemon.c's own functions, run on a computer.

Needs a workspace made by tools/bootstrap.py: TEXT_TREE or RNG_TEST_TREE, else build/upstream; skipped without one.
"""
import os
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def function(game, head):
    start = game.index('\n' + head) + 1
    return game[start:game.index('\n}\n', start) + 3]


class NatureChange(unittest.TestCase):
    def test_production_code(self):
        tree = Path(os.environ.get('TEXT_TREE') or os.environ.get('RNG_TEST_TREE') or ROOT / 'build/upstream').resolve()
        if not (tree / 'src/pokemon.c').is_file():
            self.skipTest('needs a bootstrapped, patched workspace')
        game = (tree / 'src/pokemon.c').read_text(encoding='utf-8')
        substruct = game[game.index('#define SUBSTRUCT_CASE('):]
        substruct = substruct[:substruct.index('/* GameFreak called GetMonData')]
        ctr = game[game.index('static bool8 CtrPersonalityShiny('):]
        ctr = ctr[:ctr.index('\n#endif')]
        code = '\n'.join([substruct,
                          function(game, 'static void EncryptBoxMon(struct BoxPokemon *boxMon)\n{'),
                          function(game, 'static void DecryptBoxMon(struct BoxPokemon *boxMon)\n{'),
                          function(game, 'static u16 CalculateBoxMonChecksum(struct BoxPokemon *boxMon)\n{'),
                          ctr])
        source = (ROOT / '3ds_port/tests/nature_change_test.c').read_text(encoding='utf-8')
        with tempfile.TemporaryDirectory() as tmp:
            c, exe = Path(tmp) / 'nature.c', Path(tmp) / ('nature.exe' if os.name == 'nt' else 'nature')
            c.write_text(source.replace('/* PRODUCTION */', code), encoding='utf-8')
            subprocess.run([os.environ.get('CC', 'gcc'), '-std=gnu11', '-O2', '-Wall', str(c), '-o', str(exe)], check=True)
            run = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(run.returncode, 0, run.stdout)
            self.assertIn('PASS nature change', run.stdout)


if __name__ == '__main__':
    unittest.main()
