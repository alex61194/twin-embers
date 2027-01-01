"""The game glue of the companion and the visible wilds' review (recipe 0391), checked by its text: the decisions are the port's, run by
the host tests (follower_trail_test.c, wilds_core_test.c); this keeps the lines that call them, and their order."""
import json
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RECIPE = ROOT / 'patches/pokefirered/0391-companion-and-visible-wilds-review.json'
MOODS = ROOT / 'patches/pokefirered/0410-companion-says-its-mood.json'

MENUS = ROOT / 'patches/pokefirered/0412-shiny-star-and-colours-in-the-menus.json'
SHINY = ROOT / 'patches/pokefirered/0411-shiny-wilds-show-themselves.json'


def added(path, recipe=RECIPE):
    doc = json.loads(recipe.read_text(encoding='utf-8'))
    row = next(f for f in doc['files'] if f['path'] == path)
    return ''.join(line['port'] for line in row['lines'] if 'port' in line)


class CompanionRecipeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.move = added('src/event_object_movement.c')

    def test_the_companion_is_not_what_stands_on_a_tile(self):
        self.assertIn('if (gObjectEvents[i].localId == LOCALID_CTR_FOLLOWER)', self.move)

    def test_the_trail_is_the_headers(self):
        for call in ('CtrFollowerTrail_Direction(', 'CtrFollowerTrail_Speed(', 'CtrFollowerTrail_Plan(', 'CtrFollowerTrail_RestFrame('):
            self.assertEqual(self.move.count(call), 1, call)
        self.assertIn('sCtrTrailCount -= used;', self.move)

    def test_the_link_rooms_have_no_companion(self):
        self.assertIn('if (IsUpdateLinkStateCBActive())', self.move)

    def test_the_maps_own_objects_come_first(self):
        room = self.move[self.move.index('static void CtrObjects_MakeRoom(const struct ObjectEventTemplate *template)\n'):]
        self.assertLess(room.index('CtrWildsCore_FarthestSlot('), room.index('else if (CtrFollower_Get() != NULL)'))

    def test_the_save_has_none_of_the_ports_objects(self):
        self.assertIn('CtrObjects_StripSaved(gSaveBlock1Ptr->objectEvents);', added('src/load_save.c'))
        strip = self.move[self.move.index('void CtrObjects_StripSaved('):]
        for guard in ('OBJ_EVENT_GFX_BOY', 'MOVEMENT_TYPE_NONE', 'LOCALID_CTR_FOLLOWER', 'CTRW_MARK'):
            self.assertIn(guard, strip)

    def test_a_wild_appears_out_of_sight_of_both_tiles_of_a_step(self):
        self.assertIn('CtrWildsCore_InSight(dx, dy) || CtrWildsCore_InSight(cx - player->previousCoords.x', self.move)

    def test_the_wild_that_fights_is_taken_when_the_field_comes_back(self):
        self.assertIn('sCtrWildFought = slot + 1;', self.move)
        self.assertIn('if (!drawn && sCtrWildFought != 0)', self.move)
        self.assertIn('CtrWildsCore_Forget(&gCtrWilds, sCtrWildFought - 1);', self.move)
        self.assertIn('CtrWild_Remove(sCtrWildFought - 1);', self.move)

    def test_only_a_connection_keeps_the_wilds(self):
        self.assertEqual(self.move.count('sCtrWildCarry = TRUE;'), 1)        # CtrFollower_CameraShift: the camera crossed into the next map
        self.assertEqual(self.move.count('sCtrWildCarry = FALSE;'), 1)       # every update, so a later warp never finds it set
        self.assertIn('if (carry)\n', self.move)

    def test_shiny_pictures(self):
        self.assertIn('IsMonShiny(mon) ? gfx + CTR_NPC_FOLLOWER_SHINY : gfx', self.move)
        self.assertIn('*gfx += CTR_NPC_FOLLOWER_SHINY;', added('src/wild_encounter.c'))


class CompanionMoodTest(unittest.TestCase):
    """What it says when talked to (recipe 0410): the choice is follower_mood_test.c's; the words of the four languages are here."""
    LANGS = ('ES', 'DE', 'FR', 'EN')

    @classmethod
    def setUpClass(cls):
        cls.text = added('src/data/ctr_companion_moods.h', MOODS)
        parts = re.split(r'^#(?:if|elif|else|endif).*$', cls.text, flags=re.M)[1:5]
        cls.lines = {lang: dict(re.findall(r'sCtrMood_(\w+)\[\] = _\("(.*)"\);', part)) for lang, part in zip(cls.LANGS, parts)}

    def test_every_language_has_every_line(self):
        table = re.findall(r'\[CTRM_(\w+)\] = \{(.*)\}', self.text)
        self.assertEqual(len(table), 11)
        names = [name for _, row in table for name in re.findall(r'sCtrMood_(\w+)', row)]
        for index, (mood, row) in enumerate(table):
            self.assertEqual(re.findall(r'sCtrMood_(\w+)', row), [f'{mood}{n + 1}' for n in range(3 if index < 5 else 2)])
        for lang in self.LANGS:
            self.assertEqual(sorted(self.lines[lang]), sorted(names), lang)

    def test_the_order_is_the_headers(self):
        header = (ROOT / '3ds_port/include/3ds_follower_mood.h').read_text(encoding='utf-8')
        enum = header[header.index('enum'):header.index('CTRM_MOODS')]
        self.assertEqual(re.findall(r'CTRM_(\w+)', enum), re.findall(r'\[CTRM_(\w+)\] = \{', self.text)[1:])

    def test_each_fits_the_message_box(self):
        for lang in self.LANGS:
            for name, text in self.lines[lang].items():
                self.assertEqual(text.count('{STR_VAR_1}'), 1, (lang, name))
                rows = text.split('\\n')
                self.assertLessEqual(len(rows), 2, (lang, name))
                for row in rows:            # 208 pixels at 6 each at most; the name has up to ten letters
                    self.assertLessEqual(len(row.replace('{STR_VAR_1}', 'W' * 10)), 34, (lang, name))

    def test_the_words_are_the_languages(self):
        for name in self.lines['EN']:
            self.assertEqual(len({self.lines[lang][name] for lang in self.LANGS}), 4, name)

    def test_talking_holds_the_player_until_the_box_closes(self):
        self.assertIn('CtrFollower_Talk(position.x, position.y) == TRUE)', added('src/field_control_avatar.c', MOODS))
        self.assertIn('{0x69, 0x67, 0, 0, 0, 0, 0x66, 0x6D, 0x68, 0x6B, 0x02}', added('src/event_object_movement.c', MOODS))


class ShinyWildsTest(unittest.TestCase):
    def test_the_core_decides_and_a_silhouette_keeps_its_secret(self):
        move = added('src/event_object_movement.c', SHINY)
        guard = 'if (w->shiny && !CtrOptions_WildSilhouette() && !CtrWild_InDarkTower())'
        self.assertLess(move.index(guard), move.index('CtrWildsCore_Sparkle(&gCtrWilds, slot, sense.dx, sense.dy)'))
        self.assertEqual(move.count('PlaySE(SE_SHINY);'), 1)

    def test_the_stars_give_back_what_they_take(self):
        move = added('src/event_object_movement.c', SHINY)
        self.assertEqual(move.count('FreeSpritePaletteByTag(ANIM_TAG_GOLD_STARS);'), 2)
        self.assertEqual(move.count('FreeSpriteTilesByTag(ANIM_TAG_GOLD_STARS);'), 3)

    def test_what_is_seen_is_what_is_fought(self):
        wild = added('src/wild_encounter.c', SHINY)
        self.assertIn('if (!out->roamer)', wild)
        self.assertIn('CtrOptions_ShinyPersonality(out->personality, T1_READ_32(gSaveBlock2Ptr->playerTrainerId), CtrWildsCore_Seed(&gCtrWilds))', wild)
        self.assertEqual(wild.count('gCtrShinyDecided = TRUE;'), 2)
        self.assertEqual(wild.count('gCtrShinyDecided = FALSE;'), 2)
        self.assertIn('!gCtrShinyDecided && CtrOptions_ShinyOdds()', added('src/pokemon.c', SHINY))


class ShinyMenusTest(unittest.TestCase):
    def test_an_egg_never_tells(self):
        self.assertIn("m->shiny = species != SPECIES_NONE && !egg && GET_SHINY_VALUE(otId, personality) < SHINY_ODDS;",
                      added('src/pokemon_storage_system_tasks.c', MENUS))
        self.assertIn('out->shiny = !screen->isEgg && IsMonShiny(&screen->currentMon);', added('src/pokemon_summary_screen.c', MENUS))
        self.assertIn('return !GetMonData(mon, MON_DATA_IS_EGG) && IsMonShiny(mon);', added('src/trade.c', MENUS))

    def test_the_pairs_are_nibbles_for_every_icon(self):
        text = (ROOT / '3ds_port/include/3ds_shiny_icon_map.h').read_text(encoding='utf-8')
        rows = re.findall(r'^    \{(.*)\},$', text, re.M)
        self.assertEqual(len(rows), 414)
        self.assertTrue(all(len(re.findall(r'0x[0-9a-f]{2}\b', row)) == 8 for row in rows))
        self.assertNotRegex(rows[0], '[1-9a-f][,}]|0x[1-9a-f]')        # the egg has none
        self.assertTrue(all(re.search('0x(0[1-9a-f]|[1-9a-f])', row) for key, row in enumerate(rows[:387]) if key not in (0, 327)))     # Spinda's shiny colours are nearly its own


if __name__ == '__main__':
    unittest.main()
