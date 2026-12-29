#!/usr/bin/env python3
"""Walk every event script and every text it can show, in each language, and say what is wrong.

    check_dialogues.py TREE [--pack en=en.pak] [--pack es=es.pak]

TREE is a workspace made by tools/bootstrap.py whose generated map data exists (`make generated` there, or any build); its
event_scripts.s is assembled with arm-none-eabi-as. For every language with a layout (builder/firered3ds_builder/recipes/
firered-*/event_scripts-*.json) it checks that the labels keep their order and that the lists the game reads as halfwords are
aligned. With that language's data pack (yours, made from your ROM; nothing of it is printed but label names) it also checks:

  * every pointer in the scripts, as the ROM has it, against the label the build links it to;
  * that every script holds known commands from its label to its end;
  * that every text ends before the next label, holds only known control codes and glyphs, and no \\p page asks for a third line.
"""
import argparse
import bisect
import glob
import json
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import rex  # noqa: E402

LANGS = {'es': 'ab8f6bfe', 'de': '18a3758c', 'fr': 'fc663907'}
OPS = {int(k): v[0] for k, v in json.loads((ROOT / 'tools/lang_es/script_ops.json').read_text()).items()}
ENDS = {0x02, 0x03, 0x05, 0x08, 0x0C, 0x0D}                  # end, return, goto, gotostd, returnram, endram
TRAINERBATTLE = 0x5C
TRAINER_POINTERS = {0: 2, 1: 3, 2: 3, 3: 1, 4: 3, 5: 2, 6: 4, 7: 3, 8: 4, 9: 2}
ALIGNED = re.compile(r'(_Items(_Shop\w+)?|_TMs|_Vitamins|_XItems)$')
# Texts of the original with three lines on a page (the last two are shown by nobody, the others by screens of their own), and
# scripts it calls texts.
ORIGINAL = re.compile(r'^(Help_|gPikachuIntro_|gControlsGuide_|SafariZone_South_Text_GoodLuck$|SootopolisCity_Text_)|Braille')
NOT_TEXT = re.compile(r'^CeladonCity_GameCorner_Text_(DefeatedGrunt|GruntExit(West)?)$')
CTRL = {1: 1, 2: 1, 3: 1, 4: 3, 5: 1, 6: 1, 7: 0, 8: 1, 9: 0, 10: 0, 11: 2, 12: 1, 13: 1, 14: 1, 15: 0, 16: 2, 17: 1, 18: 1,
        19: 1, 20: 1, 21: 0, 22: 0, 23: 0, 24: 0}


def assemble(tree, out):
    """The object event_scripts.s makes, by the Makefile's own pipe."""
    pre = tree / 'tools/preproc/preproc'
    if not pre.is_file():
        subprocess.run(['make', '-s', '-C', str(pre.parent)], check=True)
    pipe = (f'{pre} data/event_scripts.s charmap.txt | arm-none-eabi-cpp -Iinclude -I. - | {pre} -ie data/event_scripts.s charmap.txt'
            " | sed -e 's/\\.4byte/\\.int/g;s/\\.2byte/\\.short/g' | arm-none-eabi-as -mcpu=mpcore --defsym MODERN=1"
            f' --defsym FIRERED=1 --defsym ENGLISH=1 --defsym REVISION=0 -I. -o {out} -')
    subprocess.run(['bash', '-o', 'pipefail', '-c', pipe], cwd=tree, check=True)


def pack_file(pack, name):
    data = Path(pack).read_bytes()
    count, index = struct.unpack_from('<IQ', data, 36)
    key = 0xCBF29CE484222325
    for byte in name.encode():
        key = ((key ^ byte) * 0x100000001B3) & (2 ** 64 - 1)
    for i in range(count):
        ident, _, _, at, size = struct.unpack_from('<QIIQI', data, index + i * 40)
        if ident == key:
            return data[at:at + size]
    raise SystemExit(f'{pack}: no {name}')


def walk(data, at):
    """The command offsets of the script at `at`, up to the one that ends it; the last is None if one is not a command."""
    found = []
    while at < len(data):
        op = data[at]
        size = 6 + 4 * TRAINER_POINTERS.get(data[at + 1], 99) if op == TRAINERBATTLE else OPS.get(op)
        if size is None or size > 100:
            return found + [None]
        found.append(at)
        if op in ENDS:
            break
        at += size
    return found


def text_faults(data, at, limit):
    line, faults = 1, []
    while True:
        if at >= limit:
            return faults + ['does not end before the next label']
        c = data[at]
        if c == 0xFF:
            return faults
        if c == 0xFC:
            if data[at + 1] not in CTRL:
                return faults + [f'control code {data[at + 1]}']
            at += 2 + CTRL[data[at + 1]]
            continue
        line = line + 1 if c == 0xFE else 2 if c == 0xFA else 1 if c == 0xFB else line
        if line == 3 and c == 0xFE:
            faults.append('a page of three lines')
        at += 2 if c in (0xF7, 0xF8, 0xF9, 0xFD) else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('tree', type=Path)
    parser.add_argument('--pack', action='append', default=[], metavar='LANG=FILE')
    args = parser.parse_args()
    packs = dict(p.split('=', 1) for p in args.pack)
    with tempfile.TemporaryDirectory() as tmp:
        assemble(args.tree.resolve(), Path(tmp) / 'scripts.o')
        obj = rex.Obj.load(Path(tmp) / 'scripts.o')
        sec = obj.section('script_data')
        source = bytes(obj.data(sec))
        labels, local, pointers = {}, {}, {}
        for y in obj.symbols:
            if y.shndx == sec.index and y.name and y.type != 3 and not y.name.startswith('$'):
                labels.setdefault(y.value, y.name)
                local.setdefault(y.name, y.value)
        for r in obj.relocs(sec):
            y = obj.symbols[r.symbol]
            if y.shndx == sec.index:
                pointers[r.offset] = (0 if y.type == 3 else y.value) + int.from_bytes(source[r.offset:r.offset + 4], 'little', signed=True)

    scripts, todo, bad = {}, [o for o, n in labels.items() if '_EventScript_' in n or n.startswith('EventScript_')], 0
    faulty = []
    text = {o for o, n in labels.items() if re.search(r'(^|_)Text_', n) and not NOT_TEXT.search(n)}
    # The source itself: what each script does, and the texts it names.
    while todo:
        start = todo.pop()
        if start in scripts or start in text:
            continue
        scripts[start] = steps = walk(source, start)
        if steps[-1] is None:
            faulty.append(start)
            continue
        for at in steps:
            for k in range(1, OPS.get(source[at], 6) if source[at] != TRAINERBATTLE else 0):
                if at + k in pointers and source[at] in (0x04, 0x05, 0x06, 0x07):
                    todo.append(pointers[at + k])
                elif at + k in pointers and source[at] in (0x0F, 0x67, 0x9B):
                    text.add(pointers[at + k])
    # A label called a script that is a text in the source (cable_club.inc has one).
    text |= set(faulty)
    for start in faulty:
        del scripts[start]

    for lang in ['en', *LANGS]:
        faults, base = [], 0
        if lang == 'en':
            place = {o: o for o in labels}
            sites = [[o, o] for o in pointers]
        else:
            layout = {}
            for part in sorted(glob.glob(str(ROOT / f'builder/firered3ds_builder/recipes/firered-{LANGS[lang]}/event_scripts-*.json'))):
                for key, value in json.loads(Path(part).read_text()).items():
                    layout[key] = layout.get(key, []) + value if isinstance(value, list) else value
            place, sites, base = {int(k): v for k, v in layout['pos']}, layout['sites'], layout['es_start']
        order = [place[o] for o in sorted(place)]
        if order != sorted(order):
            faults.append('labels out of order')
        faults += [f'{n}: at {place[o]}, not aligned' for o, n in labels.items() if ALIGNED.search(n) and 'Text' not in n and (place[o] + base) % 4]
        if lang in packs:
            data = pack_file(packs[lang], 'gamedata/asm/event_scripts.bin')
            if base:
                for at, us in sites:
                    if us in pointers and pointers[us] in place:
                        real = struct.unpack_from('<I', data, at)[0] - 0x08000000 - base
                        if real != place[pointers[us]]:
                            faults.append(f'{labels.get(pointers[us])}: linked at {place[pointers[us]]}, the ROM has it at {real}')
            for start in scripts:
                if start in place and walk(data, place[start])[-1] is None:
                    faults.append(f'{labels.get(start)}: not a script')
            ends = sorted(set(order)) + [len(data)]
            for start in text & set(place):
                limit = ends[bisect.bisect_right(ends, place[start])]
                found = text_faults(data, place[start], limit)
                if ORIGINAL.search(labels[start]):
                    found = [f for f in found if 'three' not in f]
                faults += [f'{labels[start]}: {f}' for f in found]
        print(f'{lang}: {len(scripts)} scripts, {len(text)} texts, {len(pointers)} pointers{"" if lang in packs else " (layout only: no pack)"}: '
              f'{len(faults)} faults')
        for fault in faults:
            print('  ' + fault)
        bad += len(faults)
    return 1 if bad else 0


if __name__ == '__main__':
    raise SystemExit(main())
