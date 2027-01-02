/* The Gen 4 split of physical and special moves (see include/3ds_move_split.h): by the move, not by its type. */
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "3ds_move_split.h"
#include "3ds_settings.h"

/* Gen 3 decides a move's class by its type (the first ten types are physical, the rest special); Gen 4 decides it by the move. The types
 * with a class of their own have exceptions, listed here as the moves of the types that FireRed has: the physical ones of the special types
 * and the special ones of the physical types. Hidden Power and Weather Ball keep their type's class (Gen 4 did the same). */
static const unsigned short kPhysicalOfSpecialType[] = {
    /* Fire */ MOVE_FIRE_PUNCH, MOVE_BLAZE_KICK, MOVE_SACRED_FIRE, MOVE_FLAME_WHEEL,
    /* Water */ MOVE_WATERFALL, MOVE_DIVE, MOVE_CRABHAMMER, MOVE_CLAMP,
    /* Grass */ MOVE_VINE_WHIP, MOVE_RAZOR_LEAF, MOVE_NEEDLE_ARM, MOVE_BULLET_SEED, MOVE_LEAF_BLADE,
    /* Electric */ MOVE_THUNDER_PUNCH, MOVE_SPARK, MOVE_VOLT_TACKLE,
    /* Ice */ MOVE_ICE_PUNCH, MOVE_ICE_BALL,
    /* Dragon */ MOVE_OUTRAGE, MOVE_DRAGON_CLAW,
    /* Dark */ MOVE_BITE, MOVE_CRUNCH, MOVE_FAINT_ATTACK, MOVE_KNOCK_OFF, MOVE_PURSUIT, MOVE_THIEF, MOVE_BEAT_UP,
};
static const unsigned short kSpecialOfPhysicalType[] = {
    /* Normal */ MOVE_SWIFT, MOVE_HYPER_BEAM, MOVE_RAZOR_WIND, MOVE_TRI_ATTACK, MOVE_UPROAR, MOVE_HYPER_VOICE, MOVE_SONIC_BOOM, MOVE_SNORE, MOVE_SPIT_UP,
    /* Flying */ MOVE_GUST, MOVE_AEROBLAST, MOVE_AIR_CUTTER,
    /* Poison */ MOVE_SLUDGE, MOVE_SLUDGE_BOMB, MOVE_SMOG, MOVE_ACID,
    /* Ground */ MOVE_MUD_SLAP,
    /* Rock */ MOVE_ANCIENT_POWER,
    /* Bug */ MOVE_SILVER_WIND,
    /* Ghost */ MOVE_SHADOW_BALL, MOVE_NIGHT_SHADE,
    /* Steel */ MOVE_DOOM_DESIRE,
};

static int InList(const unsigned short *list, unsigned count, unsigned move)
{
    for (unsigned i = 0; i < count; ++i)
        if (list[i] == move)
            return 1;
    return 0;
}

int CtrMoveSplit_IsPhysical(unsigned move, unsigned type)
{
    int typePhysical = type < TYPE_MYSTERY;

    if (type == TYPE_MYSTERY)
        return 0;
    if (!CtrSettings_Extra(CTR_EXTRA_SPLIT) || move == MOVE_NONE || move == MOVE_HIDDEN_POWER || move == MOVE_WEATHER_BALL)
        return typePhysical;
    if (typePhysical)
        return !InList(kSpecialOfPhysicalType, sizeof(kSpecialOfPhysicalType) / sizeof(kSpecialOfPhysicalType[0]), move);
    return InList(kPhysicalOfSpecialType, sizeof(kPhysicalOfSpecialType) / sizeof(kPhysicalOfSpecialType[0]), move);
}

int CtrMoveSplit_IsSpecial(unsigned move, unsigned type)
{
    return type != TYPE_MYSTERY && !CtrMoveSplit_IsPhysical(move, type);
}
