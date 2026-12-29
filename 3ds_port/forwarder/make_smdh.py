"""The forwarder's SMDH (HOME Menu name, description, author and icon), as bannertool's makesmdh writes it.

    python3 make_smdh.py --title T --description D --author A --icon icon48.png OUT.smdh

Pure Python: a computer without bannertool can still give the shortcut the right version, together with a banner
already made (BANNER_BNR= in the Makefile). The icon is a 48x48 PNG, 8-bit RGB or RGBA, not interlaced.
"""
import argparse
import struct
import zlib
from pathlib import Path

SIZE = 0x36C0
LIMITS = (('title', 0x40), ('description', 0x80), ('author', 0x40))      # UTF-16 units, the final zero included
REGION_FREE = 0x7FFFFFFF
FLAGS = 0x0001 | 0x0004 | 0x0100                                          # visible, 3D allowed, usage recorded


def read_png(raw):
    """A 48x48 8-bit RGB/RGBA PNG as rows of (r, g, b, a)."""
    if raw[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError('the icon is not a PNG')
    pos, data, head = 8, b'', None
    while pos + 8 <= len(raw):
        length, kind = struct.unpack('>I4s', raw[pos:pos + 8])
        body = raw[pos + 8:pos + 8 + length]
        if kind == b'IHDR':
            head = struct.unpack('>IIBBBBB', body)
        elif kind == b'IDAT':
            data += body
        pos += 12 + length
    if head is None or head[:3] != (48, 48, 8) or head[3] not in (2, 6) or head[6]:
        raise ValueError('the icon must be a 48x48 PNG, 8-bit RGB or RGBA, not interlaced')
    bpp = 4 if head[3] == 6 else 3
    data, stride, before, rows = zlib.decompress(data), 48 * bpp, bytes(48 * bpp), []
    if len(data) != 48 * (stride + 1):
        raise ValueError('the icon PNG is damaged')
    for y in range(48):
        kind, line = data[y * (stride + 1)], bytearray(data[y * (stride + 1) + 1:(y + 1) * (stride + 1)])
        for i in range(stride):
            a, b, c = line[i - bpp] if i >= bpp else 0, before[i], before[i - bpp] if i >= bpp else 0
            if kind == 4:
                p = a + b - c
                add = min((abs(p - a), 0, a), (abs(p - b), 1, b), (abs(p - c), 2, c))[2]
            else:
                add = (0, a, b, (a + b) // 2)[kind]
            line[i] = (line[i] + add) & 0xFF
        rows.append([tuple(line[x * bpp:x * bpp + 3]) + (line[x * bpp + 3] if bpp == 4 else 255,) for x in range(48)])
        before = bytes(line)
    return rows


def halve(rows):
    """Each pixel of the small icon is the mean of four."""
    return [[tuple(sum(rows[y + j][x + i][c] for j in (0, 1) for i in (0, 1)) // 4 for c in range(4))
             for x in range(0, len(rows), 2)] for y in range(0, len(rows), 2)]


def tiles(rows):
    """RGB565 in the console's order: 8x8 tiles, each in Morton order; a transparent pixel is black."""
    out = bytearray()
    for ty in range(0, len(rows), 8):
        for tx in range(0, len(rows), 8):
            for n in range(64):
                x = (n & 1) | (n >> 1 & 2) | (n >> 2 & 4)
                y = (n >> 1 & 1) | (n >> 2 & 2) | (n >> 3 & 4)
                r, g, b, a = rows[ty + y][tx + x]
                r, g, b = (v * a // 255 for v in (r, g, b))
                out += struct.pack('<H', r >> 3 << 11 | g >> 2 << 5 | b >> 3)
    return bytes(out)


def smdh(title, description, author, icon):
    names = b''
    for (what, units), text in zip(LIMITS, (title, description, author)):
        raw = text.encode('utf-16-le')
        if len(raw) > (units - 1) * 2:
            raise ValueError(f'the {what} is longer than {units - 1} characters')
        names += raw.ljust(units * 2, b'\0')
    settings = bytes(16) + struct.pack('<I', REGION_FREE) + bytes(12) + struct.pack('<I', FLAGS) + bytes(12)
    out = b'SMDH' + bytes(4) + names * 16 + settings + bytes(8) + tiles(halve(icon)) + tiles(icon)
    assert len(out) == SIZE
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    for name in ('title', 'description', 'author'):
        ap.add_argument('--' + name, required=True)
    ap.add_argument('--icon', type=Path, required=True)
    ap.add_argument('out', type=Path)
    args = ap.parse_args()
    args.out.write_bytes(smdh(args.title, args.description, args.author, read_png(args.icon.read_bytes())))


if __name__ == '__main__':
    main()
