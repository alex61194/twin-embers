"""The forwarder's SMDH writer (3ds_port/forwarder/make_smdh.py) and the CIA check (tools/check_forwarder.py), on synthetic files."""
import struct
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / '3ds_port/forwarder')]
import check_forwarder
import make_art
import make_smdh

ICON = [[(x * 5, y * 5, 128, 255) for x in range(48)] for y in range(48)]


def description(version):
    return f'Twin Embers v{version}, a FireRed port for the 3DS (shortcut)'


def pack(code):
    """The console's backwards LZSS with literals only."""
    body = bytearray()                                   # written from the end towards the start
    data = code[::-1]
    for n in range(0, len(data), 8):
        body.append(0)
        body += data[n:n + 8]
    out = bytes(body[::-1])
    out += bytes(-len(out) % 4)
    footer = 8 + (-len(body) % 4)
    total = len(body) + footer
    out = bytes(body[::-1]) + b'\xff' * (footer - 8)
    return out + struct.pack('<II', total | footer << 24, 0)


def cia(version, code, icon_version=None, compressed=True):
    parts = {'.code': pack(code) if compressed else code,
             'icon': make_smdh.smdh('Twin Embers', description(icon_version or version), 'alex61194', ICON)}
    table, blob = b'', b''
    for name, data in parts.items():
        table += struct.pack('<8sII', name.encode(), len(blob), len(data))
        blob += data + bytes(-len(data) % 0x200)
    ncch = bytearray(0x400)
    ncch[0x100:0x104] = b'NCCH'
    ncch[0x18F] = 4                                      # not encrypted
    ncch[0x20D] = 1 if compressed else 0
    struct.pack_into('<I', ncch, 0x1A0, 2)
    return bytes(0x40) + bytes(ncch) + table.ljust(0x200, b'\0') + blob


def program(version, games=check_forwarder.GAMES):
    return b'\0'.join([b'code' * 9, *(g.encode() for g in games), b'Twin Embers v' + version.encode(), b''])


class Forwarder(unittest.TestCase):
    def test_smdh_layout(self):
        raw = make_smdh.smdh('Twin Embers', description('1.2.3'), 'alex61194', ICON)
        self.assertEqual((len(raw), raw[:8]), (0x36C0, b'SMDH' + bytes(4)))
        for language in range(16):
            at = 8 + 0x200 * language
            self.assertEqual(raw[at + 0x80:at + 0x180].decode('utf-16-le').rstrip('\0'), description('1.2.3'))
        self.assertEqual(struct.unpack_from('<I', raw, 0x2018)[0], 0x7FFFFFFF)
        self.assertEqual(struct.unpack_from('<I', raw, 0x2028)[0], 0x105)
        # Morton order: the second pixel is to the right of the first, the third under it.
        first, right, under = struct.unpack_from('<3H', raw, 0x24C0)
        self.assertEqual((first, right, under), (16, 5 >> 3 << 11 | 16, 5 >> 2 << 5 | 16))
        with self.assertRaises(ValueError):
            make_smdh.smdh('T', 'x' * 128, 'A', ICON)

    def test_reads_the_icon_png(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'icon.png'
            make_art.write_png(path, ICON)
            self.assertEqual(make_smdh.read_png(path.read_bytes()), ICON)
        with self.assertRaises(ValueError):
            make_smdh.read_png(b'not a picture')

    def test_a_good_forwarder_passes(self):
        for compressed in (True, False):
            self.assertEqual(check_forwarder.problems(cia('0.7.1', program('0.7.1'), compressed=compressed), '0.7.1'), [])

    def test_an_old_description_is_refused(self):
        """What v0.7.1 shipped: the new program with the icon of v0.5.1."""
        bad = check_forwarder.problems(cia('0.7.1', program('0.7.1'), icon_version='0.5.1'), '0.7.1')
        self.assertEqual(len(bad), 1)
        self.assertIn('v0.5.1', bad[0])

    def test_an_old_program_and_a_missing_language_are_refused(self):
        bad = check_forwarder.problems(cia('0.7.1', program('0.7.10', check_forwarder.GAMES[:3])), '0.7.1')
        self.assertEqual(len(bad), 2)
        self.assertIn('twinembers-fr.3dsx', bad[1])

    def test_damaged_files_are_refused(self):
        good = cia('0.7.1', program('0.7.1'))
        for broken in (b'', b'not a CIA', good[:0x700]):
            with self.assertRaises((ValueError, struct.error)):
                check_forwarder.problems(broken, '0.7.1')


if __name__ == '__main__':
    unittest.main()
