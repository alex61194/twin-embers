#!/usr/bin/env python3
"""Checks a TwinEmbers-Forwarder.cia before it is published: the version its HOME Menu description and its own screen show,
and that it starts the game of every language. Reads the file only; needs no key (makerom leaves this CIA unencrypted).

    python3 tools/check_forwarder.py TwinEmbers-Forwarder.cia [--version X.Y.Z]
"""
import argparse
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAMES = tuple(f'/3ds/twinembers/twinembers{lang}.3dsx' for lang in ('', '-es', '-de', '-fr'))


def decompress(data):
    """The .code section as the 3DS unpacks it (LZSS from the end backwards)."""
    if len(data) < 8:
        raise ValueError('the code section is too short')
    sizes, extra = struct.unpack('<II', data[-8:])
    packed, footer = sizes & 0xFFFFFF, sizes >> 24
    if not 8 <= footer <= packed <= len(data) or extra > 0x1000000:
        raise ValueError('the code section is not compressed as expected')
    out = bytearray(data) + bytearray(extra)
    src, dst, stop = len(data) - footer, len(out), len(data) - packed
    while src > stop:
        src -= 1
        flags = out[src]
        for bit in range(7, -1, -1):
            if src <= stop:
                break
            if flags >> bit & 1:
                if src - 2 < stop:
                    raise ValueError('the code section is damaged')
                src -= 2
                pair = out[src] | out[src + 1] << 8
                count, back = (pair >> 12) + 3, (pair & 0xFFF) + 3
                if dst - count < stop or dst - 1 + back >= len(out):
                    raise ValueError('the code section is damaged')
                for _ in range(count):
                    dst -= 1
                    out[dst] = out[dst + back]
            else:
                src -= 1
                dst -= 1
                out[dst] = out[src]
    return bytes(out)


def sections(cia):
    """The ExeFS of the CIA's program: {name: bytes}, .code unpacked."""
    at = cia.find(b'NCCH')
    if at < 0x100:
        raise ValueError('no program in this file: is it a CIA?')
    base = at - 0x100
    if not cia[base + 0x18F] & 4:
        raise ValueError('the program is encrypted: this tool reads the CIA as makerom writes it')
    exefs = base + struct.unpack_from('<I', cia, base + 0x1A0)[0] * 0x200
    compressed = cia[base + 0x200 + 0x0D] & 1          # the exheader's flag
    found = {}
    for n in range(10):
        name, offset, size = struct.unpack_from('<8sII', cia, exefs + n * 16)
        if size:
            start = exefs + 0x200 + offset
            if start + size > len(cia):
                raise ValueError('the CIA is cut short')
            found[name.rstrip(b'\0').decode('ascii')] = cia[start:start + size]
    if compressed and '.code' in found:
        found['.code'] = decompress(found['.code'])
    return found


def problems(cia, version):
    found, bad = sections(cia), []
    icon, code = found.get('icon', b''), found.get('.code', b'')
    if icon[:4] != b'SMDH' or not code:
        return ['no icon or no code in the program']
    for language in range(16):
        text = icon[0x88 + 0x200 * language:0x188 + 0x200 * language].decode('utf-16-le').split('\0')[0]
        if re.findall(r'v(\d+\.\d+\.\d+)', text) != [version]:
            bad.append(f'the HOME Menu description is "{text}", not version {version}')
            break
    if re.search(rb'v%s(?![\d.]*\d)' % re.escape(version.encode()), code) is None:
        bad.append(f'the shortcut\'s own screen does not show v{version}')
    bad += [f'it does not start {game}' for game in GAMES if game.encode() + b'\0' not in code]
    return bad


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('cia', type=Path)
    ap.add_argument('--version', help='default: TWIN_EMBERS_VERSION in 3ds_port/Makefile')
    args = ap.parse_args()
    version = args.version or re.search(r'^TWIN_EMBERS_VERSION := (\S+)', (ROOT / '3ds_port/Makefile').read_text(encoding='utf-8'), re.M)[1]
    bad = problems(args.cia.read_bytes(), version)
    for line in bad:
        print('FORWARDER: ' + line, file=sys.stderr)
    if not bad:
        print(f'OK: the forwarder is v{version} and starts the {len(GAMES)} games')
    return 1 if bad else 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (ValueError, OSError, struct.error) as exc:
        sys.exit(f'FORWARDER: {exc}')
