/* Part of 3ds_bottom.c (kept apart to keep that file under the source audit's size cap). */

/* HOME's panel after its first page: the statistics and the achievements (STATISTICS, Extras) and Nuzlocke's (the rules are on). The page
 * in sHomeStats is 0 for the first, else PT_PAGE_*; one the options no longer give is left. */
static int HomePageOpen(int page)
{
    if (page == PT_PAGE_NUZLOCKE)
        return CtrOptions_Nuzlocke() != 0;
    return page >= PT_PAGE_STATS && page < PT_PAGE_NUZLOCKE && CtrOptions_ExtraStats();
}

static int HomePageNext(int page)
{
    for (int next = page + 1; next <= PT_PAGE_NUZLOCKE; ++next)
        if (HomePageOpen(next))
            return next;
    return 0;                                           /* past the last: back to the panel */
}

/* The numbers the achievements count, read from the game. */
static void AchvValues(uint32_t value[CTR_ACHV_VALUES])
{
    value[CTR_ACHV_STEPS] = CtrSave_Stat(0);
    value[CTR_ACHV_BATTLES] = CtrSave_Stat(1);
    value[CTR_ACHV_CAUGHT] = CtrSave_Stat(2);
    value[CTR_ACHV_TRAINERS] = CtrSave_Stat(3);
    value[CTR_ACHV_CENTERS] = CtrSave_Stat(4);
    value[CTR_ACHV_MINUTES] = CtrSave_Stat(5);
    value[CTR_ACHV_BADGES] = CtrSave_BadgeCount();
    value[CTR_ACHV_SEEN] = CtrSave_DexSeen();
    value[CTR_ACHV_DEX] = CtrSave_DexCaught();
}

static void HomePanelPages(CtrPokeTouchView *t)
{
    static unsigned sTick;
    uint32_t value[CTR_ACHV_VALUES];

    if (sHomeStats && !HomePageOpen(sHomeStats))
        sHomeStats = 0;
    t->homeStatsOn = (uint8_t)(CtrOptions_ExtraStats() ? 1 : CtrOptions_Nuzlocke() ? 2 : 0);
    t->homePage = (uint8_t)(sHomePanel ? sHomeStats : 0);
    t->homeStats = (uint8_t)(t->homePage != 0);
    t->homeNuzOn = (uint8_t)(CtrOptions_Nuzlocke() != 0);
    t->homeNuzCapOn = (uint8_t)(CtrOptions_NuzLevelCap() != 0);
    for (int k = 0; k < 6; ++k)
        t->homeStat[k] = t->homePage == PT_PAGE_STATS ? CtrSave_Stat(k) : 0;
    if (CtrOptions_ExtraStats() && (t->homePage >= PT_PAGE_ACHV || (++sTick & 31u) == 0)) {
        AchvValues(value);                              /* a goal is kept once reached, whichever page is open */
        CtrSettings_UnlockAchievements(CtrAchv_Reached(value));
        if (t->homePage >= PT_PAGE_ACHV && t->homePage < PT_PAGE_NUZLOCKE)
            memcpy(t->homeAchvValue, value, sizeof(value));
    }
    t->homeAchvMask = CtrSettings_Achievements();
    t->homeAchvSel = (uint8_t)sHomeGoal;
    if (t->homePage == PT_PAGE_NUZLOCKE) {
        t->homeNuzAreas = (uint16_t)CtrSave_Nuz(0);
        t->homeNuzLost = (uint16_t)CtrSave_Nuz(1);
        t->homeNuzHere = (uint8_t)(CtrSave_Nuz(2) != 0);
        t->homeNuzCap = (uint8_t)CtrSave_Nuz(3);
        memset(t->homeGrave, 0, sizeof(t->homeGrave));
        for (int i = 0; i < PT_GRAVE_SHOWN; ++i) {
            uint8_t name[11];
            unsigned level = 0;

            if (CtrSave_Grave(i, &level, name) == 0)
                break;
            t->homeGrave[i].level = (uint8_t)(level ? level : 1);
            CtrText_CopyFireRed(name, t->homeGrave[i].name, sizeof(t->homeGrave[i].name));
        }
    }
}
