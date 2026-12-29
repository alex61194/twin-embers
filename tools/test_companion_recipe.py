"""The game glue of the companion and the visible wilds' review (recipe 0391), checked by its text: the decisions are the port's, run by
the host tests (follower_trail_test.c, wilds_core_test.c); this keeps the lines that call them, and their order."""
import json
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RECIPE = ROOT / 'patches/pokefirered/0391-companion-and-visible-wilds-review.json'


def added(path):
    doc = json.loads(RECIPE.read_text(encoding='utf-8'))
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

    def test_talking_never_stops_the_player(self):
        control = added('src/field_control_avatar.c')
        self.assertIn('CtrFollower_Talk(position.x, position.y);', control)
        self.assertNotIn('return', control)

    def test_shiny_pictures(self):
        self.assertIn('IsMonShiny(mon) ? gfx + CTR_NPC_FOLLOWER_SHINY : gfx', self.move)
        self.assertIn('*gfx += CTR_NPC_FOLLOWER_SHINY;', added('src/wild_encounter.c'))


if __name__ == '__main__':
    unittest.main()
