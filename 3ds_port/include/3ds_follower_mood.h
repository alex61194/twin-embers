/* What the companion says of itself when the player talks to it (3ds_port, with a host test): which mood, and which of its lines.
 *
 * What hurts comes first, as the player can do something about it: a status condition, then a quarter of its HP or less. A companion
 * that is well shows how fond it is of the player, from its friendship (0-255; most start at 70). It smiles from CTRM_FRIENDLY up. */
#ifndef CTR_FOLLOWER_MOOD_H
#define CTR_FOLLOWER_MOOD_H

enum
{
    CTRM_WARY = 0, CTRM_CALM, CTRM_FRIENDLY, CTRM_HAPPY, CTRM_DEVOTED,         /* friendship */
    CTRM_ASLEEP, CTRM_POISONED, CTRM_BURNED, CTRM_FROZEN, CTRM_PARALYZED, CTRM_WEAK,
    CTRM_MOODS
};

#define CTRM_LINES 3            /* lines of each friendship mood */
#define CTRM_LINES_HURT 2       /* and of each of the others */

/* The game's STATUS1 bits (the glue asserts they are these). */
#define CTRM_ST_SLEEP 0x07
#define CTRM_ST_POISON 0x88
#define CTRM_ST_BURN 0x10
#define CTRM_ST_FREEZE 0x20
#define CTRM_ST_PARALYSIS 0x40

static inline int CtrFollowerMood_Pick(unsigned status, unsigned hp, unsigned maxHp, unsigned friendship)
{
    if (status & CTRM_ST_SLEEP)
        return CTRM_ASLEEP;
    if (status & CTRM_ST_POISON)
        return CTRM_POISONED;
    if (status & CTRM_ST_BURN)
        return CTRM_BURNED;
    if (status & CTRM_ST_FREEZE)
        return CTRM_FROZEN;
    if (status & CTRM_ST_PARALYSIS)
        return CTRM_PARALYZED;
    if (hp * 4 <= maxHp)
        return CTRM_WEAK;
    return friendship < 50 ? CTRM_WARY : friendship < 120 ? CTRM_CALM : friendship < 180 ? CTRM_FRIENDLY
         : friendship < 220 ? CTRM_HAPPY : CTRM_DEVOTED;
}

static inline int CtrFollowerMood_Smiles(int mood)
{
    return mood >= CTRM_FRIENDLY && mood <= CTRM_DEVOTED;
}

/* One of the mood's lines, by any changing number, never the one said last (last: what this returned before for the same mood, or -1). */
static inline int CtrFollowerMood_Line(int mood, int last, unsigned seed)
{
    unsigned lines = mood <= CTRM_DEVOTED ? CTRM_LINES : CTRM_LINES_HURT;

    if (last < 0 || (unsigned)last >= lines)
        return (int)(seed % lines);
    return (int)((last + 1 + seed % (lines - 1)) % lines);
}

#endif
