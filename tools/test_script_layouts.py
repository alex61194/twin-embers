"""The shop lists of the event scripts are read as halfwords: they sit on a word in every language, as in the ROMs. The Spanish and French
layouts had Viridian City's a byte early, on the padding: its shop listed no real item and its clerk's first line never came.

tools/check_dialogues.py checks the rest (every script, text and pointer), with a toolchain and your own data packs.
"""
import json
import unittest
from pathlib import Path

RECIPES = Path(__file__).resolve().parents[1] / 'builder/firered3ds_builder/recipes'
# USA offsets of the item lists (check_dialogues.py ALIGNED), and of the script right after Viridian City's.
LISTS = [32048, 32072, 32100, 32132, 43236, 44372, 45860, 47580, 48344, 49540, 49600, 49788, 49872, 49928, 56164, 61588, 61760, 63016,
         70052, 73472, 74528, 74968]
VIRIDIAN, AFTER = 43236, 43248


class ScriptLayouts(unittest.TestCase):
    def test_shop_lists_are_aligned(self):
        for lang, sha in (('es', 'ab8f6bfe'), ('de', '18a3758c'), ('fr', 'fc663907')):
            layout = {}
            for part in sorted((RECIPES / f'firered-{sha}').glob('event_scripts-*.json')):
                for key, value in json.loads(part.read_text()).items():
                    layout[key] = layout.get(key, []) + value if isinstance(value, list) else value
            place = {int(k): v for k, v in layout['pos']}
            with self.subTest(lang):
                self.assertEqual([o for o in LISTS if (place[o] + layout['es_start']) % 4], [])
                self.assertEqual(place[AFTER] - place[VIRIDIAN], AFTER - VIRIDIAN)
                order = [place[o] for o in sorted(place)]
                self.assertEqual(order, sorted(order))


if __name__ == '__main__':
    unittest.main()
