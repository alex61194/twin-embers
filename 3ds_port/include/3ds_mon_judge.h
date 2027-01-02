#ifndef CTR_MON_JUDGE_H
#define CTR_MON_JUDGE_H

/* What the Summary's STATS page says about a Pokemon's nature and IVs: which stat its nature raises and lowers (drawn red and
 * blue, as the fourth generation's Summary does) and a one-word verdict on its IVs in the manner of the Bill's-judge of
 * later games. Pure functions of the numbers FireRed already reports, so the host tests run them. */

/* The lower screen lists the five stats as Attack, Defense, Sp. atk, Sp. def, Speed; FireRed's natures are numbered in
 * blocks of five that raise Attack, Defense, Speed, Sp. atk, Sp. def (and lower the stat of the same place in the block). */
static inline int CtrJudge_UiStat(unsigned gameStat)
{
    static const signed char toUi[5] = {0, 1, 4, 2, 3};

    return gameStat < 5 ? toUi[gameStat] : -1;
}

/* The lower screen's stat (0 Attack ... 4 Speed) this nature raises, -1 for a nature that raises none (Hardy, Docile,
 * Serious, Bashful, Quirky) or a number that is no nature. */
static inline int CtrJudge_NatureRaised(unsigned nature)
{
    return nature < 25 && nature / 5 != nature % 5 ? CtrJudge_UiStat(nature / 5) : -1;
}

static inline int CtrJudge_NatureLowered(unsigned nature)
{
    return nature < 25 && nature / 5 != nature % 5 ? CtrJudge_UiStat(nature % 5) : -1;
}

/* The IVs' total and its verdict: 0 decent (up to 90), 1 good (91 to 120), 2 very good (121 to 150), 3 outstanding (151
 * to 186; the total of six perfect IVs). The thresholds are the fourth generation's own. */
static inline int CtrJudge_IvTotal(const unsigned char iv[6])
{
    int sum = 0;

    for (int i = 0; i < 6; ++i)
        sum += iv[i] > 31 ? 31 : iv[i];
    return sum;
}

static inline int CtrJudge_IvTier(const unsigned char iv[6])
{
    int sum = CtrJudge_IvTotal(iv);

    return sum <= 90 ? 0 : sum <= 120 ? 1 : sum <= 150 ? 2 : 3;
}

#endif
