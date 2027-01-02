/* Poke Ball: HOME's notebook on the whole lower screen (included at the end of 3ds_poketouch.c): STATISTICS, ACHIEVEMENTS and NUZLOCKE as three tabs,
 * the pages HOME's panel opens from its money block. A tap on a tab shows that page, a tap on an achievement tells what it asks for in the note, and
 * the round button goes back to the panel. CtrPokeTouch_NotebookHit follows this geometry. */
#define BN_PAGES 3

static const uint8_t kBnPage[BN_PAGES] = {PT_PAGE_STATS, PT_PAGE_ACHV, PT_PAGE_NUZLOCKE};
/* FireRed's item for each achievement, in the order of kCtrAchv. */
static const uint16_t kBnItem[CTR_ACHV_COUNT] = {360, 259, 207, 196, 362, 187, 4, 3, 2, 361, 198, 363, 260, 109, 93, 265, 197, 45};

static CtrPokeTouchRect BnkTab(int i)
{
    CtrPokeTouchRect r = {(int16_t)(6 + i * 104), 6, 100, 22};
    return r;
}

static CtrPokeTouchRect BnGoal(int i)
{
    CtrPokeTouchRect r = {(int16_t)(6 + i % 6 * 52), (int16_t)(31 + i / 6 * 46), 49, 43};
    return r;
}

int CtrPokeTouch_NotebookOn(const CtrPokeTouchView *v)
{
    return sStyleBall && IsHome(v) && v->homePanel && v->homeStats;
}

/* The page of a tab, whether the options give it now. */
static int BnHas(const CtrPokeTouchView *v, int i)
{
    return kBnPage[i] == PT_PAGE_NUZLOCKE ? v->homeNuzOn : v->homeStatsOn == 1;
}

static int BnCurrent(const CtrPokeTouchView *v)
{
    return v->homePage == PT_PAGE_NUZLOCKE ? 2 : v->homePage >= PT_PAGE_ACHV ? 1 : 0;
}

/* PT_NB_TAB + a page, PT_NB_GOAL + an achievement, PT_NB_BACK, or -1. */
int CtrPokeTouch_NotebookHit(const CtrPokeTouchView *v, int x, int y)
{
    if (!CtrPokeTouch_NotebookOn(v))
        return -1;
    if (UiIn(&sBfExit, x, y))
        return PT_NB_BACK;
    for (int i = 0; i < BN_PAGES; ++i) {
        CtrPokeTouchRect r = BnkTab(i);

        if (BnHas(v, i) && UiIn(&r, x, y))
            return PT_NB_TAB + kBnPage[i];
    }
    for (int i = 0; i < CTR_ACHV_COUNT && BnCurrent(v) == 1; ++i) {
        CtrPokeTouchRect r = BnGoal(i);

        if (UiIn(&r, x, y))
            return PT_NB_GOAL + i;
    }
    return -1;
}

/* An item's icon as a flat shape in one colour, for a goal not reached yet. */
static void BnShape(unsigned item, int x, int y, uint16_t colour)
{
    int slot = BItemIcon(item);

    for (int v = 0; slot >= 0 && v < 24; ++v)
        for (int u = 0; u < 24; ++u)
            if (sBIcon[slot].pixels[v * 24 + u])
                Px(x + u, y + v, colour);
}

static const char *const kStatName[6] = {CTR_TR("Steps", "Pasos", "Schritte", "Pas"), CTR_TR("Battles", "Combates", "K\xC3\xA4mpfe", "Combats"),
                                         CTR_TR("Pok\xC3\xA9mon caught", "Pok\xC3\xA9mon capturados", "Gefangene Pok\xC3\xA9mon", "Pok\xC3\xA9mon captur\xC3\xA9s"),
                                         CTR_TR("Trainer battles", "Contra entrenadores", "Trainerk\xC3\xA4mpfe", "Combats de dresseur"),
                                         CTR_TR("Center visits", "Visitas al Centro", "Center-Besuche", "Visites au Centre"),
                                         CTR_TR("Play time", "Tiempo de juego", "Spielzeit", "Temps de jeu")};

static void BnStats(const CtrPokeTouchView *v)
{
    for (int i = 0; i < 6; ++i) {
        int x = 6 + i % 2 * 156, y = 32 + i / 2 * 46;
        char text[24];

        BmCard(x, y, 152, 43);
        UiText(kStatName[i], x + 10, y + 5, BM_DIM, BM_CARD_FACE, 1, x + 148);
        if (i == 5)
            snprintf(text, sizeof(text), "%u:%02u", (unsigned)v->homeStat[i] / 60, (unsigned)v->homeStat[i] % 60);
        else
            CountText(text, sizeof(text), v->homeStat[i]);
        UiText(text, x + 142 - UiTextWidth(text, 2), y + 22, BL_REDTXT, BM_CARD_FACE, 2, x + 150);
    }
    BfNote(CTR_TR("Statistics", "Estad\xC3\xADsticas", "Statistik", "Statistiques"),
           CTR_TR("What this game has counted so far.", "Lo que llevas en esta partida.", "Was dieses Spiel bisher gez\xC3\xA4hlt hat.", "Le bilan de cette partie."));
}

/* What a goal asks for, in words: "Catch 100 Pokemon". */
static void BnGoalText(char *out, size_t size, int id)
{
    static const char *const ask[CTR_ACHV_VALUES] = {
        CTR_TR("Walk %s steps.", "Da %s pasos.", "Gehe %s Schritte.", "Faites %s pas."),
        CTR_TR("Fight %s battles.", "Lucha en %s combates.", "Bestreite %s K\xC3\xA4mpfe.", "Livrez %s combats."),
        CTR_TR("Battle %s trainers.", "Lucha con %s entrenadores.", "K\xC3\xA4mpfe gegen %s Trainer.", "Affrontez %s dresseurs."),
        CTR_TR("Catch %s Pok\xC3\xA9mon.", "Captura %s Pok\xC3\xA9mon.", "Fange %s Pok\xC3\xA9mon.", "Capturez %s Pok\xC3\xA9mon."),
        CTR_TR("Visit a Center %s times.", "Ve %s veces a un Centro.", "Besuche %s Mal ein Center.", "Allez %s fois au Centre."),
        CTR_TR("Play for %s hours.", "Juega %s horas.", "Spiele %s Stunden.", "Jouez %s heures."),
        CTR_TR("Badges to win: %s.", "Medallas que ganar: %s.", "Orden zu gewinnen: %s.", "Badges \xC3\xA0 gagner : %s."),
        CTR_TR("See %s species.", "Ve %s especies.", "Sieh %s Arten.", "Voyez %s esp\xC3\xA8" "ces."),
        CTR_TR("Own %s species.", "Consigue %s especies.", "Besitze %s Arten.", "Poss\xC3\xA9" "dez %s esp\xC3\xA8" "ces.")};
    char goal[16];

    CountText(goal, sizeof(goal), kCtrAchv[id].value == CTR_ACHV_MINUTES ? kCtrAchv[id].goal / 60 : kCtrAchv[id].goal);
    snprintf(out, size, ask[kCtrAchv[id].value], goal);
}

static void BnAchievements(const CtrPokeTouchView *v)
{
    int sel = v->homeAchvSel < CTR_ACHV_COUNT ? v->homeAchvSel : 0, done = (int)(v->homeAchvMask >> sel & 1u);
    char text[40], have[16], goal[16], body[96];
    unsigned value = v->homeAchvValue[kCtrAchv[sel].value], target = kCtrAchv[sel].goal, unit = kCtrAchv[sel].value == CTR_ACHV_MINUTES ? 60 : 1;

    for (int i = 0; i < CTR_ACHV_COUNT; ++i) {
        CtrPokeTouchRect r = BnGoal(i);
        int got = (int)(v->homeAchvMask >> i & 1u);
        uint32_t now = v->homeAchvValue[kCtrAchv[i].value], full = kCtrAchv[i].goal;

        UiRoundFill(r.x, r.y, r.w, r.h, 5, i == sel ? EM_WHITE : got ? BM_CARD_EDGE : BM_PILL_EDGE);
        UiRoundFill(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 4, got ? UI_RGB(252, 236, 196) : BM_PILL);
        if (got) {
            BItemDraw(kBnItem[i], r.x + 12, r.y + 4, 1);
            for (int k = 0; k < 7; ++k)                 /* a tick: what the bar was */
                Fill(r.x + 20 + k, r.y + (k < 3 ? 33 + k : 37 - k), 2, 3, UI_RGB(200, 128, 16));
            continue;
        }
        BnShape(kBnItem[i], r.x + 12, r.y + 4, UI_RGB(206, 92, 88));
        UiRoundFill(r.x + 8, r.y + 31, 33, 7, 3, BM_PILL_EDGE);
        Fill(r.x + 10, r.y + 33, 1 + (int)(28ull * (now < full ? now : full) / full), 3, BL_PINK);
    }
    CountText(have, sizeof(have), (value < target ? value : target) / unit);
    CountText(goal, sizeof(goal), target / unit);
    snprintf(text, sizeof(text), unit == 60 ? "%s/%s h" : "%s/%s", have, goal);
    if (done)
        snprintf(text, sizeof(text), "%s", CTR_TR("Done!", "\xC2\xA1Logrado!", "Geschafft!", "R\xC3\xA9ussi !"));
    UiText(kAchvName[sel], 14, BF_NOTE_Y, BL_BAND, BL_WHITE, 1, 180);
    UiTextRight(text, 14 + BF_NOTE_W, BF_NOTE_Y, done ? UI_RGB(40, 140, 60) : BL_REDTXT, BL_WHITE, 1);
    BnGoalText(body, sizeof(body), sel);
    UiText(body, 14, BF_NOTE_Y + 15, BF_DIM, BL_WHITE, 1, 14 + BF_NOTE_W);
    snprintf(body, sizeof(body), CTR_TR("You have %d of %d.", "Llevas %d de %d.", "Du hast %d von %d.", "Vous en avez %d sur %d."), CtrAchv_Count(v->homeAchvMask), CTR_ACHV_COUNT);
    UiText(body, 14, BF_NOTE_Y + 28, BF_DIM, BL_WHITE, 1, 14 + BF_NOTE_W);
}

/* This area, the areas used and the level cap at the left; at the right the last Pokemon lost, each with a grey ball. */
static void BnNuzlocke(const CtrPokeTouchView *v)
{
    const char *here = v->homeNuzHere ? CTR_TR("Catch used", "Captura usada", "Fang genutzt", "Capture faite")
                                      : CTR_TR("Catch free", "Captura libre", "Fang frei", "Capture libre");
    const char *label[2] = {CTR_TR("Areas used", "Zonas usadas", "Gebiete", "Zones"), CTR_TR("Level cap", "Nivel m\xC3\xA1x.", "Level-Limit", "Niveau max")};
    char text[24];
    int w;

    BmCard(6, 32, 118, 136);
    BmStrip(8, 34, 114, CTR_TR("This area", "Esta zona", "Dieses Gebiet", "Cette zone"));
    if (v->homeNuzHere)
        BnShape(4, 53, 62, UI_RGB(200, 192, 192));
    else
        BItemDraw(4, 53, 62, 1);
    w = UiTextWidth(here, 1);
    UiText(here, 65 - w / 2, 94, v->homeNuzHere ? BM_DIM : BL_REDTXT, BM_CARD_FACE, 1, 120);
    for (int i = 0; i < 2; ++i) {
        int y = 122 + i * 22;

        Fill(14, y - 7, 102, 1, BM_RULE);
        UiText(label[i], 14, y, BM_DIM, BM_CARD_FACE, 1, 96);
        if (i == 0)
            snprintf(text, sizeof(text), "%u", (unsigned)v->homeNuzAreas);
        else if (v->homeNuzCapOn)
            snprintf(text, sizeof(text), "%u", (unsigned)v->homeNuzCap);
        else
            snprintf(text, sizeof(text), "%s", CTR_TR("Off", "No", "Aus", "Non"));
        UiTextRight(text, 116, y, BL_REDTXT, BM_CARD_FACE, 1);
    }
    BmCard(128, 32, 186, 136);
    BmStrip(130, 34, 182, CTR_TR("Fallen", "Ca\xC3\xAD" "dos", "Gefallene", "Tomb\xC3\xA9s"));
    snprintf(text, sizeof(text), "%u", (unsigned)v->homeNuzLost);
    UiTextRight(text, 304, 40, EM_WHITE, BM_STRIP, 1);
    if (v->homeGrave[0].level == 0)
        UiText(CTR_TR("None yet", "Ninguno a\xC3\xBAn", "Noch keine", "Aucun"), 140, 64, BM_DIM, BM_CARD_FACE, 1, 308);
    for (int i = 0; i < PT_GRAVE_SHOWN && v->homeGrave[i].level; ++i) {
        int x = 132 + (i & 1) * 90, y = 57 + (i >> 1) * 27;
        char fit[20];

        UiRoundFill(x, y, 88, 25, 4, UI_RGB(240, 234, 232));
        BnShape(4, x + 1, y + 1, UI_RGB(206, 198, 198));
        SmallText(v->homeGrave[i].name, x + 27, y, BM_INK, UI_RGB(240, 234, 232), x + 87);
        snprintf(fit, sizeof(fit), CTR_TR("Lv%u", "Nv%u", "Lv%u", "N%u"), (unsigned)v->homeGrave[i].level);
        SmallText(fit, x + 27, y + 11, BM_DIM, UI_RGB(240, 234, 232), x + 87);
    }
    BfNote("Nuzlocke", CTR_TR("One wild Pok\xC3\xA9mon per area. The fainted do not come back.", "Un salvaje por zona. Los debilitados no vuelven.",
                              "Ein wildes Pok\xC3\xA9mon pro Gebiet. Besiegte kommen nicht zur\xC3\xBC" "ck.", "Un sauvage par zone. Les K.O. ne reviennent pas."));
}

static void BallNotebook(const CtrPokeTouchView *v)
{
    static const char *const tab[BN_PAGES] = {CTR_TR("Statistics", "Estad\xC3\xADsticas", "Statistik", "Statistiques"),
                                              CTR_TR("Achievements", "Logros", "Erfolge", "Succ\xC3\xA8s"), "Nuzlocke"};
    int now = BnCurrent(v);

    BfGround(0, 0);
    BfButton(BF_EXIT_X, BF_EXIT_Y, BF_EXIT_R, 0, 1, 0);
    for (int i = 0; i < BN_PAGES; ++i) {
        CtrPokeTouchRect r = BnkTab(i);

        if (BnHas(v, i))
            BmPill(&r, tab[i], i == now, 0, 0);
    }
    if (now == 0)
        BnStats(v);
    else if (now == 1)
        BnAchievements(v);
    else
        BnNuzlocke(v);
    sUiS = &sUiNavy;
}
