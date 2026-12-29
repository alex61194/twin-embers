/* What the companion says of itself (3ds_follower_mood.h, recipe 0410): the mood, whether it smiles, and which line.
 *
 * usage: follower_mood_test */
#include <assert.h>
#include <stdio.h>
#include "3ds_follower_mood.h"

int main(void)
{
    static const struct { unsigned friendship; int mood; } fond[] = {
        {0, CTRM_WARY}, {49, CTRM_WARY}, {50, CTRM_CALM}, {70, CTRM_CALM}, {119, CTRM_CALM}, {120, CTRM_FRIENDLY},
        {179, CTRM_FRIENDLY}, {180, CTRM_HAPPY}, {219, CTRM_HAPPY}, {220, CTRM_DEVOTED}, {255, CTRM_DEVOTED},
    };
    unsigned i, seed;
    int mood, last;

    for (i = 0; i < sizeof(fond) / sizeof(fond[0]); i++) {
        assert(CtrFollowerMood_Pick(0, 100, 100, fond[i].friendship) == fond[i].mood);
        assert(CtrFollowerMood_Smiles(fond[i].mood) == (fond[i].friendship >= 120));      /* as before the messages */
    }

    /* What hurts comes before how fond it is, and it does not smile. */
    for (i = 1; i <= 7; i++)
        assert(CtrFollowerMood_Pick(i, 1, 100, 255) == CTRM_ASLEEP);                      /* any number of turns left */
    assert(CtrFollowerMood_Pick(0x08, 100, 100, 255) == CTRM_POISONED);
    assert(CtrFollowerMood_Pick(0xF80, 100, 100, 255) == CTRM_POISONED);                  /* bad poison and its counter */
    assert(CtrFollowerMood_Pick(0x10, 100, 100, 255) == CTRM_BURNED);
    assert(CtrFollowerMood_Pick(0x20, 100, 100, 255) == CTRM_FROZEN);
    assert(CtrFollowerMood_Pick(0x40, 100, 100, 255) == CTRM_PARALYZED);
    assert(CtrFollowerMood_Pick(0, 25, 100, 255) == CTRM_WEAK);
    assert(CtrFollowerMood_Pick(0, 26, 100, 255) == CTRM_DEVOTED);
    assert(CtrFollowerMood_Pick(0, 1, 1, 70) == CTRM_CALM);                               /* Shedinja's only HP is all of it */
    for (mood = CTRM_ASLEEP; mood < CTRM_MOODS; mood++)
        assert(!CtrFollowerMood_Smiles(mood));

    /* A line the mood has, each one reachable, never the same twice running. */
    for (mood = 0; mood < CTRM_MOODS; mood++) {
        int lines = mood <= CTRM_DEVOTED ? CTRM_LINES : CTRM_LINES_HURT;

        for (last = -1; last < lines; last++) {
            unsigned seen = 0;

            for (seed = 0; seed < 60; seed++) {
                int line = CtrFollowerMood_Line(mood, last, seed);

                assert(line >= 0 && line < lines && line != last);
                seen |= 1u << line;
            }
            assert(seen == (((1u << lines) - 1) & ~(last < 0 ? 0 : 1u << last)));
        }
        assert(CtrFollowerMood_Line(mood, 9, 0xFFFFFFFFu) < lines);
    }

    printf("follower mood test passed\n");
    return 0;
}
