/* What the Summary says about a nature and the IVs (3ds_mon_judge.h): which stat each of the 25 natures raises and lowers. */
#include <assert.h>
#include <stdio.h>
#include "3ds_mon_judge.h"

enum { ATK, DEF, SPA, SPD, SPE };

int main(void)
{
    /* FireRed's order: Hardy Lonely Brave Adamant Naughty | Bold Docile Relaxed Impish Lax | Timid Hasty Serious Jolly Naive |
     *                  Modest Mild Quiet Bashful Rash | Calm Gentle Sassy Careful Quirky */
    static const signed char up[25] = {-1, ATK, ATK, ATK, ATK, DEF, -1, DEF, DEF, DEF, SPE, SPE, -1, SPE, SPE,
                                       SPA, SPA, SPA, -1, SPA, SPD, SPD, SPD, SPD, -1};
    static const signed char down[25] = {-1, DEF, SPE, SPA, SPD, ATK, -1, SPE, SPA, SPD, ATK, DEF, -1, SPA, SPD,
                                         ATK, DEF, SPE, -1, SPD, ATK, DEF, SPE, SPA, -1};
    unsigned char iv[6] = {0, 0, 0, 0, 0, 0};

    for (unsigned n = 0; n < 25; ++n) {
        assert(CtrJudge_NatureRaised(n) == up[n]);
        assert(CtrJudge_NatureLowered(n) == down[n]);
    }
    assert(CtrJudge_NatureRaised(25) == -1 && CtrJudge_NatureLowered(200) == -1);

    assert(CtrJudge_IvTier(iv) == 0 && CtrJudge_IvTotal(iv) == 0);
    for (int i = 0; i < 6; ++i)
        iv[i] = 15;
    assert(CtrJudge_IvTotal(iv) == 90 && CtrJudge_IvTier(iv) == 0);
    iv[0] = 16;
    assert(CtrJudge_IvTier(iv) == 1);
    for (int i = 0; i < 6; ++i)
        iv[i] = 20;
    assert(CtrJudge_IvTotal(iv) == 120 && CtrJudge_IvTier(iv) == 1);
    iv[0] = 21;
    assert(CtrJudge_IvTier(iv) == 2);
    for (int i = 0; i < 6; ++i)
        iv[i] = 25;
    assert(CtrJudge_IvTotal(iv) == 150 && CtrJudge_IvTier(iv) == 2);
    iv[0] = 26;
    assert(CtrJudge_IvTier(iv) == 3);
    for (int i = 0; i < 6; ++i)
        iv[i] = 31;
    assert(CtrJudge_IvTotal(iv) == 186 && CtrJudge_IvTier(iv) == 3);
    iv[0] = 255;       /* a damaged value is not counted past 31 */
    assert(CtrJudge_IvTotal(iv) == 186);
    puts("mon judge test: pass");
    return 0;
}
