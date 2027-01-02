/* The Pokemon Summary on the lower screen (3ds_poketouch.h CtrSummaryUi_*), included at the end of 3ds_poketouch.c
 * after the battle screen, whose cards, PP colours, text wrapping and Party icon cache it shares: one Summary for the
 * field's Party and the battle's, in the Llama look (cream cards, FireRed's text windows, the open tab in flame, BACK slate). It only shows what FireRed's Summary reports;
 * every page, Pokemon and move cursor is FireRed's own (3ds_bottom.c walks them with FireRed's keys). */

#include "3ds_mon_judge.h"

#define S_UP UI_RGB(200, 40, 40)      /* the stat the nature raises, as the fourth generation's Summary draws it */
#define S_DOWN UI_RGB(48, 80, 200)    /* and the one it lowers */
#define S_PERFECT UI_RGB(208, 120, 8) /* an IV of 31 */

static const CtrPokeTouchRect sSHeader = {3, 3, 314, 38};
static const CtrPokeTouchRect sSPrev = {244, 6, 34, 32}, sSNext = {281, 6, 34, 32};
static const CtrPokeTouchRect sSTab[SUI_TABS] = {{3, 45, 77, 24}, {82, 45, 77, 24}, {161, 45, 77, 24}, {240, 45, 77, 24}};
static const CtrPokeTouchRect sSBody = {3, 72, 314, 138};
static const CtrPokeTouchRect sSFooter = {3, 213, 230, 24};
static const CtrPokeTouchRect sSBack = {236, 213, 81, 24};
/* The switch in the corner of STATS' right card: EXP and the ability, or the IVs, EVs and Hidden Power. */
static const CtrPokeTouchRect sSIvSwitch = {252, 79, 58, 14};   /* Llama: the ribbon grew 10 px to the left so that "IV / EV" fits whole */
static const char *const sSTabLabel[SUI_TABS] = {CTR_TR("Info", "Info", "Info", "Infos"), CTR_TR("Stats", "Stats", "Status", "Stats"), CTR_TR("Moves", "Ataques", "Attacken", "Capac."), CTR_TR("Trainer", "Entren.", "Trainer", "Dresseur")};

/* The moves page's cards (2x2) and the details' rows (four moves, then CANCEL) and panel. */
static CtrPokeTouchRect SCard(int i)
{
    CtrPokeTouchRect r = {(int16_t)(i & 1 ? 162 : 7), (int16_t)(i & 2 ? 142 : 76), 151, 64};
    return r;
}

static CtrPokeTouchRect SRow(int i)
{
    CtrPokeTouchRect r = {7, (int16_t)(76 + 26 * i), 151, 24};
    return r;
}
static const CtrPokeTouchRect sSDetail = {162, 76, 151, 130};

int CtrSummaryUi_Tab(const CtrSummaryUiView *v)
{
    int page = v->data.page;

    return page == SUI_PAGE_SKILLS ? SUI_TAB_STATS : page >= SUI_PAGE_MOVES ? SUI_TAB_MOVES
         : v->trainer ? SUI_TAB_TRAINER : SUI_TAB_INFO;
}

/* What can be used now: an egg has only its first page (INFO, TRAINER); the previous and next Pokemon are FireRed's
 * UP and DOWN, which move the cursor instead in the move details. */
static int STabEnabled(const CtrSummaryUiView *v, int tab)
{
    return !v->loading && (!v->data.egg || tab == SUI_TAB_INFO || tab == SUI_TAB_TRAINER);
}

static int SSwitchEnabled(const CtrSummaryUiView *v)
{
    return !v->loading && v->data.page != SUI_PAGE_MOVES_INFO;
}

static int BsHit(const CtrSummaryUiView *v, int x, int y);   /* 3ds_ball_summary_impl.h */

int CtrSummaryUi_Hit(const CtrSummaryUiView *v, int x, int y)
{
    const CtrSummaryView *d = &v->data;

    if (sStyleBall)
        return BsHit(v, x, y);
    if (v->loading)
        return UiIn(&sSBack, x, y) ? SUI_HIT_BACK : -1;
    if (UiIn(&sSBack, x, y))
        return SUI_HIT_BACK;
    if (SSwitchEnabled(v) && UiIn(&sSPrev, x, y))
        return SUI_HIT_PREV;
    if (SSwitchEnabled(v) && UiIn(&sSNext, x, y))
        return SUI_HIT_NEXT;
    for (int i = 0; i < SUI_TABS; ++i)
        if (STabEnabled(v, i) && UiIn(&sSTab[i], x, y))
            return SUI_HIT_TAB + i;
    if (d->page == SUI_PAGE_SKILLS && !d->egg && UiIn(&sSIvSwitch, x, y))
        return SUI_HIT_IVTOGGLE;
    if (d->page == SUI_PAGE_MOVES)
        for (int i = 0; i < 4; ++i) {
            CtrPokeTouchRect r = SCard(i);
            if (d->moves[i] && UiIn(&r, x, y))
                return SUI_HIT_MOVE + i;
        }
    if (d->page == SUI_PAGE_MOVES_INFO) {
        for (int i = 0; i < 4; ++i) {
            CtrPokeTouchRect r = SRow(i);
            if (d->moves[i] && UiIn(&r, x, y))
                return SUI_HIT_MOVE + i;
        }
        {
            CtrPokeTouchRect r = SRow(4);
            if (!d->swapping && UiIn(&r, x, y))
                return SUI_HIT_CANCEL;
        }
    }
    return -1;
}

/* A number at the start of a Summary string ("15/15": 15; after the slash with `after`). */
static unsigned SNumber(const char *s, int after)
{
    unsigned n = 0;

    if (after) {
        const char *slash = strchr(s, '/');
        if (!slash)
            return 0;
        s = slash + 1;
    }
    while (*s == ' ')
        ++s;
    while (*s >= '0' && *s <= '9')
        n = n * 10 + (unsigned)(*s++ - '0');
    return n;
}

/* The gender symbols, 7x9: blue for male, red for female. */
static void SGender(char gender, int x, int y)
{
    static const uint8_t sMale[9] = {0x0F, 0x03, 0x05, 0x38, 0x44, 0x44, 0x44, 0x38, 0x00};
    static const uint8_t sFemale[9] = {0x1C, 0x22, 0x22, 0x22, 0x1C, 0x08, 0x3E, 0x08, 0x08};
    const uint8_t *g = gender == 'M' ? sMale : sFemale;
    uint16_t c = gender == 'M' ? UI_RGB(110, 170, 255) : sStyleBall ? BL_PINK : UI_RGB(255, 110, 120);

    if (gender != 'M' && gender != 'F')
        return;
    for (int row = 0; row < 9; ++row)
        for (int col = 0; col < 7; ++col)
            if (g[row] & (0x40 >> col)) {
                Px(x + col + 1, y + row + 1, UIS_TEXT_SH);
                Px(x + col, y + row, c);
            }
}

/* The status badge: the bridge's code (English in every language, so it is
 * the key), the label drawn for it in this build's language and its colour. */
static const struct { const char *code, *label; uint16_t color; } sSStatus[] = {
    {"PSN", CTR_TR("Psn", "Env", "Gif", "Psn"), UI_RGB(170, 80, 190)}, {"PRZ", CTR_TR("Prz", "Par", "Par", "Par"), UI_RGB(214, 170, 30)}, {"SLP", CTR_TR("Slp", "Dor", "Slf", "Som"), UI_RGB(120, 128, 150)},
    {"FRZ", CTR_TR("Frz", "Con", "Gfr", "Gel"), UI_RGB(80, 170, 220)}, {"BRN", CTR_TR("Brn", "Que", "Brt", "Br\xC3\xBB"), UI_RGB(226, 96, 48)}, {"PKR", "PKR", UI_RGB(200, 90, 160)}, {"FNT", CTR_TR("Fnt", "Deb", "Bes", "K.O."), UI_DANGER},
};

/* The badge's row for the bridge's `status`, or -1 when it shows none. */
static int SStatusIndex(const char *status)
{
    for (int i = 0; i < (int)(sizeof(sSStatus) / sizeof(sSStatus[0])); ++i)
        if (CtrTextCase_Eq(status, sSStatus[i].code))
            return i;
    return -1;
}

/* The Pokemon's icon (FireRed's 32x32 icon of the Pokemon shown, a box's too) at `scale`, decoded once per icon. */
static void SIcon(const CtrSummaryUiView *v, int x, int y, int scale)
{
    static unsigned shown;
    static int ok;
    static uint8_t pixels[32 * 32];
    static uint16_t pal[16];

    if (v->loading || !v->icon)
        return;
    if (shown != v->icon + 1u) {
        static unsigned char tiles[512];
        static unsigned short raw[16];

        shown = v->icon + 1u;
        ok = CtrBottomSummary_Icon(tiles, raw);
        for (int py = 0; ok && py < 32; ++py)
            for (int px = 0; px < 32; ++px) {
                unsigned byte = tiles[(py / 8 * 4 + px / 8) * 32 + py % 8 * 4 + px % 8 / 2];
                pixels[py * 32 + px] = (uint8_t)((byte >> (px & 1) * 4) & 15);
            }
        for (int i = 0; ok && i < 16; ++i) {
            unsigned c = raw[i];
            pal[i] = GbaColor(c);
        }
    }
    if (ok)
        UiImage(pixels, pal, 32, 32, 32, x, y, scale, 1);
}

/* The Pokemon's picture, FireRed's Summary's own (the 64x64 front picture, flipped where FireRed flips it), decoded
 * once per Pokemon shown; 0 when there is none (the caller draws the icon). With HeartGold's pictures in the pack
 * (CtrBottomSummary_Pic80) the 80x80 one, whole, centred on the same spot. */
static int SPic(const CtrSummaryUiView *v, int x, int y)
{
    static unsigned shownSerial, shownIcon;
    static int shownMon = -1, ok, size = 64;
    static uint8_t pixels[80 * 80];
    static uint16_t pal[16];

    if (v->loading || !v->icon)
        return 0;
    if (shownSerial != v->data.serial || shownMon != v->data.mon || shownIcon != v->icon) {
        static unsigned char tiles[0x800];
        static unsigned short raw[16];
        int flip = 0;

        shownSerial = v->data.serial;
        shownMon = v->data.mon;
        shownIcon = v->icon;
        static unsigned char big[80 * 80 / 2];
        size = 80;
        ok = CtrBottomSummary_Pic80(big, raw, &flip);
        for (int py = 0; ok && py < 80; ++py)
            for (int px = 0; px < 80; ++px)
                pixels[py * 80 + (flip ? 79 - px : px)] = (uint8_t)((big[py * 40 + px / 2] >> (px & 1) * 4) & 15);
        if (!ok) {
            size = 64;
            ok = CtrBottomSummary_Pic(tiles, raw, &flip);
        }
        for (int py = 0; ok && size == 64 && py < 64; ++py)
            for (int px = 0; px < 64; ++px) {
                unsigned byte = tiles[(py / 8 * 8 + px / 8) * 32 + py % 8 * 4 + px % 8 / 2];
                pixels[py * 64 + (flip ? 63 - px : px)] = (uint8_t)((byte >> (px & 1) * 4) & 15);
            }
        for (int i = 0; ok && i < 16; ++i) {
            unsigned c = raw[i];
            pal[i] = GbaColor(c);
        }
    }
    if (ok)
        UiImage(pixels, pal, size, size, size, x - (size - 64) / 2, y - (size - 64) / 2, 1, 1);
    return ok;
}

/* The Summary's pieces in the Llama look: cream raised cards for the header, the Pokemon and the moves; FireRed's text window
 * (LlWindow) for the data, with its hairlines; the chosen tab and cursor in flame, BACK slate. */
#define S_INK EM_DARK
#define S_LABEL EM_DIM
/* The same on a cream card (the header, the move cards), which is dark red in the Poke Ball style. */
#define SC_INK (sStyleBall ? EM_WHITE : EM_DARK)
#define SC_LABEL EM_CREAM_DIM
#define SC_SH (sStyleBall ? kEmCream.inkSh : EM_DARK_SH)
/* A cream raised card (the mockup's .c.cr: a lip 2 px under it). The caller has put the backdrop back under it. */
static void SCardBox(int x, int y, int w, int h)
{
    EmButton(x, y, w, h, &kEmCream, 2, 0);
}

static void SRule(int x, int y, int w)
{
    LlRule(x, y, w);
}

/* A mini bar of a stat: slate track 7 tall, the amber (or blue) fill with its light upper band. */
static void SMiniBar(int x, int y, int w, unsigned value, unsigned max, int blue)
{
    int fw = max ? (int)((unsigned long)(value > max ? max : value) * (unsigned)(w - 2) / max) : 0;
    uint16_t light = blue ? UI_RGB(168, 208, 255) : UI_RGB(255, 216, 144), dark = blue ? UI_RGB(74, 140, 240) : UI_RGB(240, 144, 48);

    UiRoundFill(x, y, w, 7, 3, LL_SLATE);
    if (fw > 1)
        Em2Fill3(x + 1, y + 1, fw, 5, 2, light, light, 2, dark);
}

static uint16_t SPpColor(unsigned pp, unsigned max)
{
    uint16_t c = BPpColor(pp, max);

    if (sStyleBall)                 /* on a dark-red card: light ones */
        return c == UI_TEXT ? EM_WHITE : c == UI_HP_MID ? UI_RGB(255, 216, 96) : UI_RGB(255, 170, 90);
    /* The battle's yellows are for a dark card: deeper ones on the light card. */
    return c == UI_TEXT ? S_INK : c == UI_HP_MID ? UI_RGB(196, 128, 0) : c == UI_WARN ? UI_RGB(222, 96, 24) : c;
}

static void SHeader(const CtrSummaryUiView *v)
{
    const CtrSummaryView *d = &v->data;
    int on = SSwitchEnabled(v);

    TsBgRect(sSHeader.x, sSHeader.y, sSHeader.w, sSHeader.h);
    SCardBox(sSHeader.x, sSHeader.y, sSHeader.w, sSHeader.h);
    LlPlate(10, 9, 26, LL_SLATE, EM_WHITE, 1);
    SIcon(v, 7, 4, 1);
    if (!v->loading) {
        char line[32];
        const char *level = d->level;
        int w;

        while (*level == ' ')
            ++level;
        Em2Text(d->nickname, 46, 8, SC_INK, SC_SH, 190);
        w = UiTextWidth(d->nickname, 1);
        if (!d->egg)
            SGender(d->gender[0], 46 + w + 4, 8);
        if (d->shiny)
            UiShinyStar(46 + w + (d->gender[0] == 'M' || d->gender[0] == 'F' ? 15 : 5), 9);
        if (d->egg)
            snprintf(line, sizeof(line), CTR_TR("Egg", "Huevo", "Ei", "Oeuf"));
        else
            snprintf(line, sizeof(line), "No.%s  %s", d->dex, d->species);
        Em2Text(line, 46, 23, SC_LABEL, SC_SH, 200);
        if (!d->egg) {
            const char *lv = CTR_TR("Lv", "Nv", "Lv", "Nv");
            int lw = UiTextWidth(level, 1);

            UiTextRight(level, 238, 8, SC_INK, SC_SH, 1);
            UiText(lv, 238 - lw - UiTextWidth(lv, 1) - 1, 8, sStyleBall ? BL_PINK : EM_VALUE, sStyleBall ? kEmCream.inkSh : UI_RGB(248, 200, 184), 1, 238);
            /* Sized by the label it draws, which is not the bridge's code outside English. */
            int st = SStatusIndex(d->status);
            if (st >= 0)
                LlTypeBadge(238 - UiTextWidth(sSStatus[st].label, 1) - 12, 22, sSStatus[st].label, sSStatus[st].color);
        }
    }
    for (int i = 0; i < 2; ++i) {
        const CtrPokeTouchRect *r = i ? &sSNext : &sSPrev;
        int pressed = on && v->pressed == (i ? SUI_HIT_NEXT : SUI_HIT_PREV);
        const EmPal *pal = on ? &kEmCream : &kEmGrey;
        int fy = EmButton(r->x, r->y, r->w, r->h, pal, 2, pressed);

        LlArrow(r->x + r->w / 2 - 6, fy + (r->h - 2 - 8) / 2, 12, 8, i, on ? EM_ARROW_ON : EmInkOn(pal));
    }
}

static void STabs(const CtrSummaryUiView *v)
{
    int shown = CtrSummaryUi_Tab(v);

    TsBgRect(sSTab[0].x, sSTab[0].y, sSTab[SUI_TABS - 1].x + sSTab[SUI_TABS - 1].w - sSTab[0].x, sSTab[0].h);
    for (int i = 0; i < SUI_TABS; ++i) {
        const CtrPokeTouchRect *r = &sSTab[i];
        const EmPal *pal = !STabEnabled(v, i) ? &kEmGrey : LlPick(shown == i && !v->loading, &kEmCream);
        int fy = EmButton(r->x, r->y, r->w, r->h, pal, 2, v->pressed == SUI_HIT_TAB + i);

        EmLabel(sSTabLabel[i], r->x, r->w, fy, r->h - 2, pal);
    }
}

static void SRowText(int x, int y, int w, const char *label, const char *value, int rule)
{
    char fit[64];
    int lw = UiTextWidth(label, 1);

    Em2Text(label, x, y, S_LABEL, EM_DARK_SH, x + w / 2);
    Em2Fit(value, w - (lw < w / 2 ? lw : w / 2) - 8, fit, sizeof(fit));
    UiTextRight(fit, x + w, y, S_INK, EM_DARK_SH, 1);
    if (rule)
        SRule(x, y + 13, w);
}

static void SInfo(const CtrSummaryUiView *v)
{
    const CtrSummaryView *d = &v->data;

    SCardBox(7, 76, 84, 130);
    LlPlate(17, 94, 64, LL_SLATE, EM_WHITE, 1);
    if (!SPic(v, 17, 94))
        SIcon(v, 17, 94, 2);
    LlWindow(95, 76, 218, 130);
    if (d->egg) {
        Em2Text(CTR_TR("Egg", "Huevo", "Ei", "Oeuf"), 107, 85, S_INK, EM_DARK_SH, 301);
        SRule(107, 98, 194);
        BDescribeN(d->hatch, 107, 103, 194, 5, S_LABEL);
        return;
    }
    {
        int second = strcmp(d->types[0], d->types[1]) != 0 && d->types[1][0];
        char hp[16], no[16];
        int w;

        snprintf(no, sizeof(no), "No.%s", d->dex);
        LlRibbonBox(7, 76, UiTextWidth(no, 1) + 18, 11, 7, LL_TL, LL_RIB_TOP, LL_RIB_BOT, no);
        w = UiTextWidth(d->types[0], 1) + 12;
        LlTypeBadge(7 + (84 - w) / 2, 168, d->types[0], UiTypeColor(d->typeIds[0]));
        if (second) {
            w = UiTextWidth(d->types[1], 1) + 12;
            LlTypeBadge(7 + (84 - w) / 2, 183, d->types[1], UiTypeColor(d->typeIds[1]));
        }
        SRowText(107, 85, 194, CTR_TR("Species", "Especie", "Spezies", "Esp\xC3\xA8" "ce"), d->species, 1);
        SRowText(107, 102, 194, CTR_TR("Item", "Objeto", "Item", "Objet"), d->item[0] ? d->item : CTR_TR("None", "Ninguno", "Keines", "Aucun"), 1);
        SRowText(107, 119, 194, CTR_TR("Nature", "Naturaleza", "Wesen", "Nature"), d->nature, 1);
        SRowText(107, 136, 194, CTR_TR("Ability", "Habilidad", "F\xC3\xA4higkeit", "Talent"), d->ability, 1);
        BDescribeN(d->abilityDesc, 107, 153, 194, 2, S_LABEL);
        snprintf(hp, sizeof(hp), "%u/%u", d->hpCur, d->hpMax);
        UiText(CTR_TR("HP", "PS", "KP", "PV"), 107, 187, S_INK, EM_DARK_SH, 1, 129);
        LlHpBar(129, 188, 112, d->hpCur, d->hpMax);
        UiTextRight(hp, 301, 187, S_INK, EM_DARK_SH, 1);
    }
}

/* The right window's other view: each stat's IV as a bar and a number, its EV as a number, and Hidden Power's type and power. */
static void SIvEv(const CtrSummaryUiView *v)
{
    static const char *const sShort[6] = {CTR_TR("HP", "PS", "KP", "PV"), CTR_TR("Atk", "Atq", "Ang", "Att"), CTR_TR("Def", "Def", "Ver", "D\xC3\xA9" "f"),
                                          CTR_TR("Sp.A", "A.Esp", "SpA", "Att. Sp\xC3\xA9."), CTR_TR("Sp.D", "D.Esp", "SpV", "D\xC3\xA9" "f. Sp\xC3\xA9."), CTR_TR("Spe", "Vel", "Ini", "Vit")};
    const CtrSummaryView *d = &v->data;
    char text[8];
    int bw;

    {
        static const char *const sTier[4] = {CTR_TR("Decent", "Correcto", "Solide", "Correct"), CTR_TR("Good", "Bueno", "Gut", "Bon"),
                                             CTR_TR("Very good", "Muy bueno", "Sehr gut", "Tr\xC3\xA8s bon"), CTR_TR("Outstanding", "Excelente", "Hervorragend", "Excellent")};
        int tier = CtrJudge_IvTier(d->iv);

        /* the verdict on the IVs' total, in the Bill's-judge manner (the top two tiers in colour: green, then gold) */
        Em2Text(sTier[tier], 172, 84, tier == 3 ? S_PERFECT : tier == 2 ? UI_RGB(40, 140, 60) : S_LABEL, EM_DARK_SH, 250);
    }
    UiTextRight("IV", 282, 96, S_LABEL, EM_DARK_SH, 1);
    UiTextRight("EV", 303, 96, S_LABEL, EM_DARK_SH, 1);
    for (int i = 0; i < 6; ++i) {
        int y = 109 + 12 * i;

        UiText(sShort[i], 172, y, S_INK, EM_DARK_SH, 1, 206);
        SMiniBar(208, y + 3, 52, d->iv[i], 31, 0);
        snprintf(text, sizeof(text), "%u", d->iv[i]);
        UiTextRight(text, 282, y, d->iv[i] >= 31 ? S_PERFECT : S_INK, EM_DARK_SH, 1);
        snprintf(text, sizeof(text), "%u", d->ev[i]);
        UiTextRight(text, 303, y, S_INK, EM_DARK_SH, 1);
    }
    SRule(172, 182, 131);
    snprintf(text, sizeof(text), "%u", d->hpPower);
    UiTextRight(text, 303, 187, S_INK, EM_DARK_SH, 1);
    bw = UiTextWidth(d->hpTypeName, 1) + 12;
    LlTypeBadge(303 - UiTextWidth(text, 1) - 6 - bw, 185, d->hpTypeName, UiTypeColor(d->hpType));
    Em2Text(CTR_TR("Hidden power", "Poder oculto", "Kraftreserve", "Puissance cach\xC3\xA9" "e"), 172, 187, S_LABEL, EM_DARK_SH, 303 - UiTextWidth(text, 1) - 10 - bw);
}

/* ---- The EXP bar of STATS (the battle HUD's look: a dark track, a glossy blue fill) ---- */
/* FireRed's six growth curves, to find which one the shown Pokemon follows from its level, its EXP and the EXP of the next level. */
static long SExpAt(int rate, long n)
{
    long c = n * n * n;

    switch (rate) {
    case 0: return c;
    case 1: return c * 4 / 5;
    case 2: return c * 5 / 4;
    case 3: return c * 6 / 5 - 15 * n * n + 100 * n - 140;
    case 4: return n <= 50 ? c * (100 - n) / 50 : n <= 68 ? c * (150 - n) / 100
                 : n <= 98 ? c * ((1911 - 10 * n) / 3) / 500 : c * (160 - n) / 100;
    default: return n < 15 ? c * ((n + 1) / 3 + 24) / 50 : n < 36 ? c * (n + 14) / 50 : c * (n / 2 + 32) / 50;
    }
}

static long SDigits(const char *s)
{
    long v = 0;

    for (; *s; ++s)
        if (*s >= '0' && *s <= '9')
            v = v * 10 + (*s - '0');
    return v;
}

/* Progress to the next level, 0..100: level 100 (or no EXP left to take) is full. */
static int SExpPercent(const CtrSummaryView *d)
{
    long lv = SDigits(d->level), e = SDigits(d->exp), n = SDigits(d->nextExp), best = -1, bestDiff = 0, base, span;

    if (lv >= 100 || lv < 1)
        return 100;
    for (int r = 0; r < 6; ++r) {
        long diff = SExpAt(r, lv + 1) - (e + n);

        if (diff < 0)
            diff = -diff;
        if (best < 0 || diff < bestDiff) {
            best = r;
            bestDiff = diff;
        }
    }
    base = SExpAt((int)best, lv);
    span = e + n - base;
    if (span <= 0 || e <= base)
        return 0;
    return (int)((e - base) * 100 / span);
}

static void SExpBar(int x, int y, int w, int pct)
{
    int lw = 24, tx = x + lw, tw = w - lw, fw = tw * pct / 100;

    Em2Text("EXP", x, y - 3, S_LABEL, EM_DARK_SH, tx);
    UiRoundFill(tx, y, tw, 7, 3, UI_RGB(24, 28, 48));
    UiRoundFill(tx + 1, y + 1, tw - 2, 5, 2, UI_RGB(32, 38, 63));
    if (pct > 0 && fw < 4)
        fw = 4;
    if (fw >= 4) {
        UiRoundFill(tx + 1, y + 1, fw - 2, 5, 2, UI_RGB(52, 124, 212));
        UiRoundFill(tx + 1, y + 1, fw - 2, 3, 1, UI_RGB(64, 152, 240));
        UiRoundFill(tx + 2, y + 1, fw - 4, 1, 0, UI_RGB(168, 224, 255));
    }
}

static void SStats(const CtrSummaryUiView *v)
{
    static const char *const sLabels[5] = {CTR_TR("Attack", "Ataque", "Angriff", "Attaque"), CTR_TR("Defense", "Defensa", "Vert.", "D\xC3\xA9" "fense"), CTR_TR("Sp. atk", "At. esp.", "Sp. Ang.", "Att. Sp\xC3\xA9."), CTR_TR("Sp. def", "Def. esp.", "Sp. Ver.", "D\xC3\xA9" "f. Sp\xC3\xA9."), CTR_TR("Speed", "Velocidad", "Init.", "Vitesse")};
    const CtrSummaryView *d = &v->data;
    char hp[16];

    LlWindow(7, 76, 151, 130);
    LlWindow(162, 76, 151, 130);
    snprintf(hp, sizeof(hp), "%u/%u", d->hpCur, d->hpMax);
    UiText(CTR_TR("HP", "PS", "KP", "PV"), 17, 84, S_INK, EM_DARK_SH, 1, 37);
    LlHpBar(37, 84, 111, d->hpCur, d->hpMax);
    UiTextRight(hp, 148, 98, S_INK, EM_DARK_SH, 1);
    for (int i = 0; i < 5; ++i) {
        int y = 114 + 18 * i;
        int up = !d->egg && CtrJudge_NatureRaised(d->natureId) == i, down = !d->egg && CtrJudge_NatureLowered(d->natureId) == i;
        /* the stat the nature raises in red and the one it lowers in blue (with a small arrow, so that colour is not the only sign) */
        int ink = up ? S_UP : down ? S_DOWN : S_INK;

        Em2Text(sLabels[i], 17, y, up ? S_UP : down ? S_DOWN : S_LABEL, EM_DARK_SH, 76);
        SMiniBar(78, y + 3, 46, SNumber(d->stats[i], 0), 180, 0);
        UiTextRight(d->stats[i], 148, y, ink, EM_DARK_SH, 1);
        if (up || down)
            for (int k = 0; k < 3; ++k) {
                int w = up ? 1 + 2 * k : 5 - 2 * k;     /* a 5 x 3 arrow beside the number, pointing up or down */

                Fill(153 - w / 2, y + 4 + k, w, 1, ink);
            }
    }
    if (!d->egg) {
        const CtrPokeTouchRect *sw = &sSIvSwitch;
        int pressed = v->pressed == SUI_HIT_IVTOGGLE;

        if (v->ivView) {
            SIvEv(v);
        } else {
            Em2Text(CTR_TR("EXP. points", "Puntos EXP.", "EP gesamt", "Points EXP"), 172, 84, S_LABEL, EM_DARK_SH, 250);
            UiTextRight(d->exp, 303, 99, S_INK, EM_DARK_SH, 1);
            SRule(172, 116, 131);
            Em2Text(CTR_TR("To next Lv.", "Para subir", "N\xC3\xA4" "chst. Lv.", "Prochain Nv."), 172, 122, S_LABEL, EM_DARK_SH, 303);
            UiTextRight(SDigits(d->level) >= 100 ? "-" : d->nextExp, 303, 122, EM2_COUNT_INK, EM2_COUNT_SH, 1);
            SExpBar(172, 144, 131, SExpPercent(d));
            SRule(172, 156, 131);
            SRowText(172, 162, 131, CTR_TR("Ability", "Habilidad", "F\xC3\xA4higkeit", "Talent"), d->ability, 0);
        }
        /* the ribbon that turns the page: orange, pressed it sinks 1 px */
        LlRibbonBox(sw->x, sw->y + (pressed ? 1 : 0), sw->w, sw->h - 1, 7, 0, UI_RGB(255, 196, 90), UI_RGB(232, 112, 28),
                    v->ivView ? CTR_TR("EXP", "EXP", "EP", "EXP") : "IV / EV");
    }
}

/* A move card of the moves page: a cream card with the type's colour as its left band, the name, the type, power,
 * accuracy and PP. An empty slot is a hollow. */
static void SMoveCard(const CtrSummaryUiView *v, int i)
{
    const CtrSummaryView *d = &v->data;
    CtrPokeTouchRect r = SCard(i);
    int fy, bw;

    if (!d->moves[i]) {
        UiRoundFill(r.x, r.y, r.w, r.h - 2, 5, UI_RGB(20, 3, 4));
        UiRoundFill(r.x + 1, r.y + 1, r.w - 2, r.h - 4, 4, UI_RGB(54, 14, 14));
        return;
    }
    fy = EmButton(r.x, r.y, r.w, r.h, &kEmCream, 2, v->pressed == SUI_HIT_MOVE + i);
    UiRoundFill(r.x + 1, fy + 1, 7, r.h - 4, 3, UiTypeColor(d->moveTypeIds[i]));
    Em2Text(d->moveNames[i], r.x + 14, fy + 7, SC_INK, SC_SH, r.x + r.w - 6);
    bw = UiTextWidth(d->moveTypes[i], 1) + 12;
    LlTypeBadge(r.x + r.w - 6 - bw, fy + 22, d->moveTypes[i], UiTypeColor(d->moveTypeIds[i]));
    {
        unsigned pp = SNumber(d->pp[i], 0), max = SNumber(d->pp[i], 1);

        UiText(CTR_TR("Pwr", "Pot", "St\xC3\xA4", "Pui"), r.x + 14, fy + 25, SC_LABEL, SC_SH, 1, r.x + 40);
        UiText(d->power[i], r.x + 40, fy + 25, SC_INK, SC_SH, 1, r.x + r.w - 6 - bw - 2);
        UiText(CTR_TR("Acc", "Pre", "Gen", "Pr\xC3\xA9"), r.x + 14, fy + 41, SC_LABEL, SC_SH, 1, r.x + 40);
        UiText(d->accuracy[i], r.x + 40, fy + 41, SC_INK, SC_SH, 1, r.x + 84);
        UiText("PP", r.x + 86, fy + 41, SC_LABEL, SC_SH, 1, r.x + 104);
        UiText(d->pp[i], r.x + 104, fy + 41, SPpColor(pp, max), SC_SH, 1, r.x + r.w - 4);
    }
}

/* A row of the move details: cream with the type's colour as its left band; FireRed's cursor in flame with its select ring and
 * cursor triangle, the move being moved (a swap) ringed, CANCEL slate. */
static void SMoveRow(const CtrSummaryUiView *v, int i)
{
    const CtrSummaryView *d = &v->data;
    CtrPokeTouchRect r = SRow(i);
    int cursor = d->cursor == i, swap = d->swapping && d->swapCursor == i && i < 4;
    int pressed = v->pressed == (i < 4 ? SUI_HIT_MOVE + i : SUI_HIT_CANCEL);
    const EmPal *pal = LlPick(cursor, i == 4 ? &kEmSlate : &kEmCream);
    int fy;

    if (i == 4 && d->swapping)
        return;
    if (cursor || swap)
        LlSelectRing(r.x, r.y, r.w, r.h);
    fy = EmButton(r.x, r.y, r.w, r.h, pal, 2, pressed);
    if (i == 4) {
        if (cursor)
            LlCursor(r.x + 9, fy + (r.h - 2 - 10) / 2, EM_CHOSEN_CURSOR);
        EmLabel(CTR_TR("Cancel", "Cancelar", "Zur\xC3\xBC" "ck", "Annuler"), r.x, r.w, fy, r.h - 2, pal);
    } else if (d->moves[i]) {
        if (!cursor)
            UiRoundFill(r.x + 1, fy + 1, 5, r.h - 4, 2, UiTypeColor(d->moveTypeIds[i]));
        if (cursor || swap)
            LlCursor(r.x + 9, fy + (r.h - 2 - 10) / 2, cursor ? EM_CHOSEN_CURSOR : EM_ARROW_ON);
        Em2Text(d->moveNames[i], r.x + 20, fy + 5, pal->ink, pal->inkSh, r.x + 108);
        UiTextRight(d->pp[i], r.x + r.w - 7, fy + 5, cursor ? pal->ink : SPpColor(SNumber(d->pp[i], 0), SNumber(d->pp[i], 1)),
                    pal->inkSh, 1);
    } else
        UiText("-", r.x + 20, fy + 5, SC_LABEL, SC_SH, 1, r.x + r.w);
}

static void SMoveDetail(const CtrSummaryUiView *v)
{
    const CtrSummaryView *d = &v->data;
    int i = d->cursor;
    const CtrPokeTouchRect *p = &sSDetail;

    LlWindow(p->x, p->y, p->w, p->h);
    if (i < 0 || i >= 4 || !d->moves[i]) {
        CtrPokeTouchRect in = {(int16_t)(p->x + 5), p->y, (int16_t)(p->w - 10), p->h};

        UiTextCentered(CTR_TR("Back to the moves", "Volver a los ataques", "Zur\xC3\xBC" "ck zu den Attacken", "Retour aux capacit\xC3\xA9s"), &in, -1, S_LABEL, EM_DARK_SH, 1);
        return;
    }
    {
        int x = p->x + 10, right = p->x + p->w - 10;

        Em2Text(d->moveNames[i], x, p->y + 8, S_INK, EM_DARK_SH, right);
        SRule(x, p->y + 22, p->w - 20);
        LlTypeBadge(x, p->y + 27, d->moveTypes[i], UiTypeColor(d->moveTypeIds[i]));
        UiText(CTR_TR("Pwr", "Pot", "St\xC3\xA4", "Pui"), x + 62, p->y + 28, S_LABEL, EM_DARK_SH, 1, right);
        UiTextRight(d->power[i], right, p->y + 28, S_INK, EM_DARK_SH, 1);
        UiText(CTR_TR("Acc", "Pre", "Gen", "Pr\xC3\xA9"), x + 62, p->y + 42, S_LABEL, EM_DARK_SH, 1, right);
        UiTextRight(d->accuracy[i], right, p->y + 42, S_INK, EM_DARK_SH, 1);
        SRule(x, p->y + 57, p->w - 20);
        BDescribeN(d->moveDesc, x, p->y + 62, p->w - 20, 5, S_LABEL);
    }
}

static void SMoves(const CtrSummaryUiView *v)
{
    if (v->data.page == SUI_PAGE_MOVES_INFO) {
        for (int i = 0; i < 5; ++i)
            SMoveRow(v, i);
        SMoveDetail(v);
    } else
        for (int i = 0; i < 4; ++i)
            SMoveCard(v, i);
}

static void STrainer(const CtrSummaryUiView *v)
{
    const CtrSummaryView *d = &v->data;
    char ribbons[8];
    const char *memo = CTR_TR("Trainer memo", "Notas entrenador", "Trainer-Memo", "M\xC3\xA9mo dresseur");

    LlWindow(7, 76, 306, 130);
    snprintf(ribbons, sizeof(ribbons), "%u", d->ribbons);
    SRowText(19, 83, 282, "OT", d->ot, 1);
    SRowText(19, 98, 282, CTR_TR("ID No.", "N.\xC2\xBA ID", "ID-Nr.", "N\xC2\xB0 ID"), d->id, 1);
    if (!d->egg) {
        SRowText(19, 113, 282, CTR_TR("Nature", "Naturaleza", "Wesen", "Nature"), d->nature, 1);
        SRowText(19, 128, 282, CTR_TR("Ribbons", "Cintas", "B\xC3\xA4nder", "Rubans"), ribbons, 1);
    }
    LlRibbonBox(14, d->egg ? 113 : 144, UiTextWidth(memo, 1) + 18, 13, 7, 0, LL_RIB_TOP, LL_RIB_BOT, memo);
    BDescribeN(d->memo, 19, d->egg ? 129 : 160, 282, d->egg ? 2 : 3, S_INK);
    if (d->egg)
        BDescribeN(d->hatch, 19, 156, 282, 3, S_LABEL);
}

static void SBody(const CtrSummaryUiView *v)
{
    TsBgRect(sSBody.x, sSBody.y, sSBody.w, sSBody.h);
    if (v->loading)
        return;
    switch (CtrSummaryUi_Tab(v)) {
    case SUI_TAB_INFO: SInfo(v); break;
    case SUI_TAB_STATS: SStats(v); break;
    case SUI_TAB_MOVES: SMoves(v); break;
    default: STrainer(v); break;
    }
}

/* The footer: what the page lets one do on a note card, and BACK (FireRed's B: out of the move details, else out of
 * the Summary), violet. */
static const char *SHint(const CtrSummaryUiView *v)
{
    return v->loading ? "" : v->data.page == SUI_PAGE_MOVES ? CTR_TR("Tap a move for its details.", "Toca un ataque para ver sus datos.", "Attacke antippen f\xC3\xBCr Details.", "Touchez pour voir les d\xC3\xA9tails.")
         : v->data.page == SUI_PAGE_MOVES_INFO ? (v->data.swapping ? CTR_TR("Tap where to move it.", "Toca d\xC3\xB3nde moverlo.", "Neuen Platz antippen.", "Touchez son nouvel emplacement.") : CTR_TR("Tap the selected move to move it.", "Toca el ataque elegido para moverlo.", "Ausgew\xC3\xA4hlte Attacke antippen zum Tauschen.", "Touchez la capacit\xC3\xA9 \xC3\xA0 d\xC3\xA9placer."))
         : v->data.egg ? "" : CTR_TR("Up / down: another Pok\xC3\xA9mon", "Arriba / abajo: otro Pok\xC3\xA9mon", "Hoch / Runter: anderes Pok\xc3\xa9mon", "Haut / bas : autre Pok\xC3\xA9mon");
}

static void SFooter(const CtrSummaryUiView *v)
{
    const char *hint = SHint(v);
    int pressed = v->pressed == SUI_HIT_BACK, w = UiTextWidth(CTR_TR("Back", "Atr\xC3\xA1s", "Zur\xC3\xBC" "ck", "Retour"), 1), fy, x;

    TsBgRect(sSFooter.x, sSFooter.y, sSBack.x + sSBack.w - sSFooter.x, sSFooter.h);
    LlWindow(sSFooter.x, sSFooter.y, sSFooter.w, sSFooter.h);
    Em2Text(hint, sSFooter.x + 12, sSFooter.y + (sSFooter.h - UI_TEXT_H) / 2, S_LABEL, EM_DARK_SH, sSFooter.x + sSFooter.w - 10);
    fy = EmButton(sSBack.x, sSBack.y, sSBack.w, sSBack.h, &kEmSlate, 2, pressed);
    x = sSBack.x + (sSBack.w - w - 12) / 2;
    LlArrow(x, fy + (sSBack.h - 2 - 10) / 2, 6, 10, 2, EmInkOn(&kEmSlate));
    UiText(CTR_TR("Back", "Atr\xC3\xA1s", "Zur\xC3\xBC" "ck", "Retour"), x + 12, fy + (sSBack.h - 2 - UI_TEXT_H) / 2, EmInkOn(&kEmSlate), EmInkShOn(&kEmSlate), 1, sSBack.x + sSBack.w);
}

static void BsDraw(const CtrSummaryUiView *v);
static void BsUpdate(const CtrSummaryUiView *old, const CtrSummaryUiView *v, CtrDirtyList *dirty);

void CtrSummaryUi_Draw(uint16_t *canvas, const CtrSummaryUiView *v)
{
    sCanvas = canvas;
    EmSurface();
    sFlatPieces = 1;
    if (sStyleBall)
        BsDraw(v);
    else {
        TsBackdrop();                   /* the embers, as PokeTouch's */
        SHeader(v);
        STabs(v);
        SBody(v);
        SFooter(v);
    }
    sFlatPieces = 0;
    sUiS = &sUiNavy;
}

static int SHeaderChanged(const CtrSummaryUiView *a, const CtrSummaryUiView *b)
{
    const CtrSummaryView *x = &a->data, *y = &b->data;
    int pa = a->pressed == SUI_HIT_PREV || a->pressed == SUI_HIT_NEXT ? a->pressed : -1;
    int pb = b->pressed == SUI_HIT_PREV || b->pressed == SUI_HIT_NEXT ? b->pressed : -1;

    return a->loading != b->loading || a->icon != b->icon || pa != pb || SSwitchEnabled(a) != SSwitchEnabled(b)
        || x->mon != y->mon || x->egg != y->egg || x->shiny != y->shiny || strcmp(x->nickname, y->nickname) || strcmp(x->species, y->species)
        || strcmp(x->level, y->level) || strcmp(x->gender, y->gender) || strcmp(x->status, y->status) || strcmp(x->dex, y->dex);
}

static int STabsChanged(const CtrSummaryUiView *a, const CtrSummaryUiView *b)
{
    int pa = a->pressed >= SUI_HIT_TAB && a->pressed < SUI_HIT_TAB + SUI_TABS ? a->pressed : -1;
    int pb = b->pressed >= SUI_HIT_TAB && b->pressed < SUI_HIT_TAB + SUI_TABS ? b->pressed : -1;

    return a->loading != b->loading || CtrSummaryUi_Tab(a) != CtrSummaryUi_Tab(b) || pa != pb || a->data.egg != b->data.egg;
}

static int SBodyChanged(const CtrSummaryUiView *a, const CtrSummaryUiView *b)
{
    int pa = a->pressed >= SUI_HIT_MOVE && a->pressed <= SUI_HIT_CANCEL ? a->pressed : -1;
    int pb = b->pressed >= SUI_HIT_MOVE && b->pressed <= SUI_HIT_CANCEL ? b->pressed : -1;

    int ia = a->pressed == SUI_HIT_IVTOGGLE, ib = b->pressed == SUI_HIT_IVTOGGLE;

    return a->loading != b->loading || a->icon != b->icon || a->trainer != b->trainer || pa != pb
        || a->ivView != b->ivView || ia != ib || memcmp(&a->data, &b->data, sizeof(a->data));
}

static int SFooterChanged(const CtrSummaryUiView *a, const CtrSummaryUiView *b)
{
    return strcmp(SHint(a), SHint(b)) || (a->pressed == SUI_HIT_BACK) != (b->pressed == SUI_HIT_BACK);
}

void CtrSummaryUi_Update(uint16_t *canvas, const CtrSummaryUiView *old, const CtrSummaryUiView *v, CtrDirtyList *dirty)
{
    sCanvas = canvas;
    EmSurface();
    sFlatPieces = 1;
    CtrDirty_Clear(dirty);
    if (sStyleBall) {
        BsUpdate(old, v, dirty);
        sFlatPieces = 0;
        sUiS = &sUiNavy;
        return;
    }
    if (SHeaderChanged(old, v)) {
        SHeader(v);
        CtrDirty_Add(dirty, sSHeader.x, sSHeader.y, sSHeader.x + sSHeader.w, sSHeader.y + sSHeader.h);
    }
    if (STabsChanged(old, v)) {
        STabs(v);
        CtrDirty_Add(dirty, sSTab[0].x, sSTab[0].y, sSTab[SUI_TABS - 1].x + sSTab[SUI_TABS - 1].w, sSTab[0].y + sSTab[0].h);
    }
    if (SBodyChanged(old, v)) {
        SBody(v);
        CtrDirty_Add(dirty, sSBody.x, sSBody.y, sSBody.x + sSBody.w, sSBody.y + sSBody.h);
    }
    if (SFooterChanged(old, v)) {
        SFooter(v);
        CtrDirty_Add(dirty, sSFooter.x, sSFooter.y, sSBack.x + sSBack.w, sSFooter.y + sSFooter.h);
    }
    sFlatPieces = 0;
    sUiS = &sUiNavy;
}
