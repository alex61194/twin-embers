#!/usr/bin/env python3
"""Mystery Gift over the relay (docs/WL-RELAY-PROTOCOL.md): the gifts file's checks, the relay's answer, and the console's reader
(3ds_port/src/3ds_gifts.c, 3ds_wl_inet.c) against it over a real connection. Run: python3 tools/test_gifts.py"""
import json
import os
import pathlib
import socket
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import wl_relay  # noqa: E402
from test_wl_inet import message, read_message  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parents[1]
GIFTS = {'gifts': [
    {'id': 1, 'kind': 'item', 'item': 4, 'amount': 5, 'title': {'en': 'Five Poke Balls', 'es': 'Cinco Poke Balls'}},
    {'id': 2, 'kind': 'pokemon', 'species': 25, 'level': 5, 'shiny': True, 'held_item': 13, 'title': 'Shiny Pikachu'},
    {'id': 3, 'kind': 'item', 'item': 13, 'title': 'Not yet', 'from': '2999-01-01'},
    {'id': 4, 'kind': 'item', 'item': 13, 'title': 'Over', 'until': '2000-01-01'},
]}


def build(name):
    exe = os.path.join(tempfile.mkdtemp(), name + '.exe')
    libs = ['-lws2_32'] if os.name == 'nt' else []
    srcs = {'gifts_test': ['3ds_gifts.c'], 'gifts_net_test': ['3ds_gifts.c', '3ds_wl_inet.c', '3ds_wl_net.c', '3ds_wl_crypto.c']}[name]
    subprocess.run([os.environ.get('CC', 'gcc'), '-std=gnu11', '-O2', '-Wall', '-Wextra', '-Werror', '-I', str(ROOT / '3ds_port/include'),
                    str(ROOT / '3ds_port/tests' / (name + '.c'))] + [str(ROOT / '3ds_port/src' / s) for s in srcs] + ['-o', exe] + libs, check=True)
    return exe


class GiftsFile(unittest.TestCase):
    def load(self, doc):
        path = os.path.join(tempfile.mkdtemp(), 'gifts.json')
        pathlib.Path(path).write_text(json.dumps(doc), encoding='utf-8')
        return wl_relay.load_gifts(path)

    def test_valid(self):
        self.assertEqual(len(self.load(GIFTS)), 4)

    def test_mistakes_are_refused(self):
        bad = [
            {'id': 0, 'kind': 'item', 'item': 4, 'title': 'x'},
            {'id': 1, 'kind': 'item', 'item': 4, 'amount': 100, 'title': 'x'},
            {'id': 1, 'kind': 'pokemon', 'species': 25, 'level': 101, 'title': 'x'},
            {'id': 1, 'kind': 'pokemon', 'title': 'x'},
            {'id': 1, 'kind': 'berry', 'item': 4, 'title': 'x'},
            {'id': 1, 'kind': 'item', 'item': 4, 'title': {'es': 'solo espanol'}},
            {'id': 1, 'kind': 'item', 'item': 4, 'title': 'x' * 36},
            {'id': 1, 'kind': 'item', 'item': 4, 'title': {'en': 'x', 'it': 'x'}},
        ]
        for g in bad:
            with self.assertRaises(ValueError, msg=g):
                self.load({'gifts': [g]})
        with self.assertRaises(ValueError):
            self.load({'gifts': [GIFTS['gifts'][0], GIFTS['gifts'][0]]})   # an id twice

    def test_only_gifts_in_force_and_language(self):
        gifts = self.load(GIFTS)
        body = wl_relay.gift_list(gifts, 1, now=1_800_000_000)
        self.assertEqual(body[0], 2)
        self.assertEqual(len(body), 1 + 2 * wl_relay.GIFT_BYTES)
        self.assertTrue(body[1 + 12:].startswith(b'Cinco Poke Balls\0'))      # Spanish where there is one
        self.assertTrue(body[1 + 48 + 12:].startswith(b'Shiny Pikachu\0'))    # English otherwise
        self.assertEqual(wl_relay.gift_list(gifts, 0, now=1_800_000_000)[13:13 + 15], b'Five Poke Balls')


class GiftsOnTheWire(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = os.path.join(tempfile.mkdtemp(), 'gifts.json')
        pathlib.Path(path).write_text(json.dumps(GIFTS), encoding='utf-8')
        cls.procs = []
        for extra in (['--gifts', path], []):
            proc = subprocess.Popen([sys.executable, '-u', str(ROOT / 'tools/wl_relay.py'), '--host', '127.0.0.1', '--port', '0', '--max-per-address', '64'] + extra,
                                    stdout=subprocess.PIPE, text=True)
            line = proc.stdout.readline()
            assert line.startswith('LISTEN '), line
            cls.procs.append((proc, int(line.split()[1])))
        cls.exe = build('gifts_net_test')

    @classmethod
    def tearDownClass(cls):
        for proc, _ in cls.procs:
            proc.kill()

    def test_the_reader_in_c(self):
        out = subprocess.run([self.exe, str(self.procs[0][1]), '1'], capture_output=True, text=True, timeout=60)
        self.assertEqual(out.returncode, 0, out.stdout + out.stderr)
        lines = out.stdout.splitlines()
        self.assertEqual(lines[0], '1 1 4 5 0 0 Cinco Poke Balls')
        self.assertEqual(lines[1], '2 2 25 5 13 1 Shiny Pikachu')
        self.assertEqual(lines[2], 'gifts_net_test ok 2')

    def test_a_relay_without_gifts_never_answers(self):
        out = subprocess.run([self.exe, str(self.procs[1][1]), '0'], capture_output=True, text=True, timeout=60)
        self.assertIn('gifts_net_test none', out.stdout)

    def test_a_malformed_request_is_ignored(self):
        s = socket.create_connection(('127.0.0.1', self.procs[0][1]), timeout=3)
        s.sendall(message(1, bytes([1]) + bytes(range(16)) + bytes([4]) + b'GIFT'))
        self.assertEqual(read_message(s)[0], 2)                      # WELCOME
        s.sendall(message(9, b'\x02\x00'))                            # a version this relay does not know
        s.sendall(message(9))                                         # no body at all
        s.sendall(message(7))                                         # PING still works after them
        self.assertEqual(read_message(s)[0], 8)
        s.sendall(message(9, b'\x01\x00'))
        reply = read_message(s)
        self.assertEqual(reply[0], 10)
        self.assertEqual(reply[1], 2)
        s.close()


class GiftsReader(unittest.TestCase):
    def test_c_reader_cases(self):
        out = subprocess.run([build('gifts_test')], capture_output=True, text=True, timeout=60)
        self.assertEqual(out.returncode, 0, out.stdout + out.stderr)
        self.assertIn('gifts_test ok', out.stdout)

    def test_the_screen(self):
        exe = os.path.join(tempfile.mkdtemp(), 'gift_screen_test.exe')
        subprocess.run([os.environ.get('CC', 'gcc'), '-std=gnu11', '-O2', '-Wall', '-Wextra', '-Werror', '-I', str(ROOT / '3ds_port/include'),
                        str(ROOT / '3ds_port/tests/gift_screen_test.c'), str(ROOT / '3ds_port/src/3ds_gift_screen.c'),
                        str(ROOT / '3ds_port/src/3ds_gifts.c'), '-o', exe], check=True)
        out = subprocess.run([exe, tempfile.mkdtemp()], capture_output=True, text=True, timeout=60)
        self.assertEqual(out.returncode, 0, out.stdout + out.stderr)
        self.assertIn('gift_screen_test ok', out.stdout)


if __name__ == '__main__':
    unittest.main()
