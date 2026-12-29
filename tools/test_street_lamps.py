#!/usr/bin/env python3
"""Every street lamp (3ds_port/include/3ds_street_lamps.h) stands on a metatile nobody could walk on, drawn under the
people, inside its city. Needs a bootstrapped tree (tools/bootstrap.py)."""
import json
import os
import re
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
COVERED = 1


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
            used = {(event['x'], event['y']) for kind in ('object_events', 'warp_events', 'coord_events', 'bg_events')
                    for event in data[kind] or []}
            self.assertTrue(places, city)
            for x, y in places:
                with self.subTest(city=city, x=x, y=y):
                    self.assertTrue(x < width and 0 < y < height)
                    block = blocks[y * width + x]
                    metatile = block & 0x3FF
                    self.assertTrue(block >> 10 & 3, 'the player can walk here')
                    word = attributes[0][metatile] if metatile < 640 else attributes[1][metatile - 640]
                    self.assertEqual(word >> 29 & 3, COVERED, 'the fence is not drawn under the people')
                    self.assertEqual(word & 0x1FF, 0, 'the metatile has a behaviour of its own (a ledge, a sign)')
                    self.assertNotIn((x, y), used, 'an event is here')


if __name__ == '__main__':
    unittest.main()
