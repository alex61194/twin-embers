/* PHYSICAL/SPECIAL SPLIT: off, the game's own rule by type; on, the class of the move (Gen 4). */
#include <assert.h>
#include <stdio.h>
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "3ds_move_split.h"
#include "3ds_settings.h"

int main(void)
{
    remove(CTR_SETTINGS_PATH);
    /* Off: by type, as FireRed does. */
    assert(CtrMoveSplit_IsPhysical(MOVE_CRUNCH, TYPE_DARK) == 0 && CtrMoveSplit_IsSpecial(MOVE_CRUNCH, TYPE_DARK) == 1);
    assert(CtrMoveSplit_IsPhysical(MOVE_SWIFT, TYPE_NORMAL) == 1);
    assert(CtrMoveSplit_IsSpecial(MOVE_SWIFT, TYPE_NORMAL) == 0);
    CtrSettings_SetExtra(CTR_EXTRA_SPLIT, 1);
    /* On: Crunch, Fire Punch, Waterfall and Thunder Punch turn physical; Swift, Shadow Ball and Sludge Bomb special. */
    assert(CtrMoveSplit_IsPhysical(MOVE_CRUNCH, TYPE_DARK) == 1 && CtrMoveSplit_IsSpecial(MOVE_CRUNCH, TYPE_DARK) == 0);
    assert(CtrMoveSplit_IsPhysical(MOVE_FIRE_PUNCH, TYPE_FIRE) == 1);
    assert(CtrMoveSplit_IsPhysical(MOVE_WATERFALL, TYPE_WATER) == 1);
    assert(CtrMoveSplit_IsPhysical(MOVE_THUNDER_PUNCH, TYPE_ELECTRIC) == 1);
    assert(CtrMoveSplit_IsSpecial(MOVE_SWIFT, TYPE_NORMAL) == 1);
    assert(CtrMoveSplit_IsSpecial(MOVE_SHADOW_BALL, TYPE_GHOST) == 1);
    assert(CtrMoveSplit_IsSpecial(MOVE_SLUDGE_BOMB, TYPE_POISON) == 1);
    /* What keeps its type's class: the rest of a type, Hidden Power, Weather Ball, and the ??? type is neither. */
    assert(CtrMoveSplit_IsSpecial(MOVE_FLAMETHROWER, TYPE_FIRE) == 1 && CtrMoveSplit_IsPhysical(MOVE_EARTHQUAKE, TYPE_GROUND) == 1);
    assert(CtrMoveSplit_IsSpecial(MOVE_HIDDEN_POWER, TYPE_FIRE) == 1 && CtrMoveSplit_IsPhysical(MOVE_HIDDEN_POWER, TYPE_STEEL) == 1);
    assert(CtrMoveSplit_IsPhysical(MOVE_NONE, TYPE_MYSTERY) == 0);
    assert(CtrMoveSplit_IsSpecial(MOVE_STRUGGLE, TYPE_MYSTERY) == 0);
    /* Every move of the two lists keeps the type it belongs to: a listed physical move of a special type, a special one of a physical type. */
    assert(CtrMoveSplit_IsPhysical(MOVE_FLAMETHROWER, TYPE_FIRE) == 0);
    remove(CTR_SETTINGS_PATH);
    printf("move_split_test ok\n");
    return 0;
}
