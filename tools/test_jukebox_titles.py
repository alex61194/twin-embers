"""The JUKEBOX list (3ds_port/src/3ds_jukebox.c) against the pinned decompilation's song numbers.

Needs a workspace made by tools/bootstrap.py: TEXT_TREE or RNG_TEST_TREE, else build/upstream; skipped without one.
"""
import os
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class JukeboxTitles(unittest.TestCase):
    def test_numbers(self):
        tree = Path(os.environ.get('TEXT_TREE') or os.environ.get('RNG_TEST_TREE') or ROOT / 'build/upstream')
        songs = tree / 'include/constants/songs.h'
        if not songs.is_file():
            self.skipTest('needs a bootstrapped workspace')
        tunes = sorted(int(n) for n in re.findall(r'^#define MUS_\w+ +(\d+)', songs.read_text(encoding='utf-8'), re.M) if int(n) != 0)
        port = (ROOT / '3ds_port/src/3ds_jukebox.c').read_text(encoding='utf-8')
        listed = [int(n) for n in re.findall(r'/\* (\d+) \*/', port)]
        self.assertEqual(listed, tunes, 'one title for each tune, in the order of the song numbers')


if __name__ == '__main__':
    unittest.main()
