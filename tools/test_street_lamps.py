#!/usr/bin/env python3
"""Every street lamp (3ds_port/include/3ds_street_lamps.h) stands on open ground, clear of fences, events and
people, and going solid (recipe 0405) leaves all of its city within reach. Needs a bootstrapped tree
(tools/bootstrap.py)."""
import json
import os
import re
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
COVERED = 1
GROUND = 3  # the elevation people walk at


def reach(free, start):
    """The metatiles of `free` that can be walked to from `start`."""
    seen, stack = {start}, [start]
    while stack:
        x, y = stack.pop()
        for step in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if step in free and step not in seen:
                seen.add(step)
                stack.append(step)
    return seen


def lamps():
    text = (ROOT / '3ds_port/include/3ds_street_lamps.h').read_text(encoding='utf-8')
    return {city: [(int(x), int(y)) for x, y in re.findall(r'\{(\d+), (\d+)\}', body)]
            for city, body in re.findall(r'kCtrLamps_(\w+)\[\] = \{(.*?)\n\};', text, re.S)}


class StreetLamps(unittest.TestCase):
    def test_places(self):
        tree = Path(os.environ.get('TEXT_TREE') or os.environ.get('RNG_TEST_TREE') or ROOT / 'build/upstream').resolve()
        if not (tree / 'data/layouts/layouts.json').is_file():
            self.skipTest('needs a bootstrapped workspace')
        layouts = {entry['id']: entry for entry in json.loads((tree / 'data/layouts/layouts.json').read_text(encoding='utf-8'))['layouts']
                   if 'id' in entry}
        cities = lamps()
        self.assertEqual(len(cities), 7)
        for city, places in cities.items():
            data = json.loads((tree / f'data/maps/{city}/map.json').read_text(encoding='utf-8'))
            layout = layouts[data['layout']]
            width, height = layout['width'], layout['height']
            blocks = struct.unpack(f'<{width * height}H', (tree / layout['blockdata_filepath']).read_bytes())
            secondary = re.sub(r'(?<=[a-z])(?=[A-Z0-9])', '_', layout['secondary_tileset'].removeprefix('gTileset_')).lower()
            attributes = [struct.unpack(f'<{len(raw) // 4}I', raw) for raw in (
                (tree / 'data/tilesets' / name / 'metatile_attributes.bin').read_bytes()
                for name in ('primary/general', f'secondary/{secondary}'))]
            tiles = [(tree / 'data/tilesets' / name / 'metatiles.bin').read_bytes()
                     for name in ('primary/general', f'secondary/{secondary}')]

            def solid(x, y):
                return bool(blocks[y * width + x] >> 10 & 3)

            def events(*kinds):
                return {(event['x'], event['y']) for kind in kinds for event in data[kind] or []}

            free = {(x, y) for y in range(height) for x in range(width) if not solid(x, y)}
            self.assertEqual(len(set(places)), len(places))
            self.assertTrue(places, city)
            for x, y in places:
                with self.subTest(city=city, x=x, y=y):
                    self.assertTrue(0 < x < width - 1 and 1 < y < height - 1)
                    block = blocks[y * width + x]
                    metatile = block & 0x3FF
                    self.assertFalse(solid(x, y), 'this is a fence, a wall or water, not open ground')
                    self.assertFalse(solid(x, y - 1) or solid(x, y - 2), 'it would be drawn over what is behind it')
                    self.assertEqual(block >> 12, GROUND)
                    word = attributes[metatile >= 640][metatile % 640]
                    self.assertEqual(word & 0x1FF, 0, 'the metatile has a behaviour of its own (grass, a ledge)')
                    entries = struct.unpack_from('<8H', tiles[metatile >= 640], metatile % 640 * 16)
                    self.assertTrue(word >> 29 & 3 == COVERED or not any(e & 0x3FF for e in entries[4:]),
                                    'something is drawn over the people here')
                    self.assertNotIn((x, y), events('object_events', 'warp_events', 'coord_events', 'bg_events'))
                    for a, b in events('object_events', 'bg_events'):
                        self.assertTrue(max(abs(a - x), abs(b - y)) > 1, 'next to a person, an item or a sign')
                    for a, b in events('warp_events'):
                        self.assertGreater(abs(a - x) + abs(b - y), 2, 'in front of a door')
            # Whatever could be reached from a metatile still can, the lamps' own aside.
            left = free - set(places)
            while left:
                start = next(iter(left))
                before, after = reach(free, start) - set(places), reach(free - set(places), start)
                self.assertEqual(before, after, f'{city}: a lamp closes a way')
                left -= after


if __name__ == '__main__':
    unittest.main()
