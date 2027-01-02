/* The Summary in the Poke Ball style, on the shared frame (3ds_ball_frame_impl.h): the Pokemon at the left with its picture, types and HP, and the
 * keys to the one before and after; at the right the four tabs over the page; the button of the ball is FireRed's B. Included after
 * 3ds_summary_ui_impl.h, whose texts, pictures and EXP arithmetic it uses, and which hands over here while the style is on. Same touch codes. */

static const CtrPokeTouchRect sBsMon = {6, 6, 110, 162}, sBsBody = {120, 32, 194, 136};
static const CtrPokeTouchRect sBsPrev = {86, 6, 30, 34}, sBsNext = {86, 68, 30, 34};         /* touch areas: the keys are 18 x 18 in their corners */
static const CtrPokeTouchRect sBsView = {125, 36, 48, 17};                                  /* the stats, or the IVs and EVs */
#define BS_X 130                                        /* the words of the page */
#define BS_W 174
#define BS_HEX_X 217
#define BS_HEX_Y 101
#define BS_HEX_R 38

static CtrPokeTouchRect BsTab(int i)
{
    CtrPokeTouchRect r = {(int16_t)(120 + 49 * i), 6, 47, 22};
    return r;
}
static CtrPokeTouchRect BsMove(int i)
{
    CtrPokeTouchRect r = {120, (int16_t)(32 + 34 * i), 194, 33};
    return r;
}

static int BsHit(const CtrSummaryUiView *v, int x, int y)
{
    const CtrSummaryView *d = &v->data;

    if (UiIn(&sBfExit, x, y))
        return SUI_HIT_BACK;
    if (v->loading)
        return -1;
    if (SSwitchEnabled(v) && UiIn(&sBsPrev, x, y))
        return SUI_HIT_PREV;
    if (SSwitchEnabled(v) && UiIn(&sBsNext, x, y))
        return SUI_HIT_NEXT;
    for (int i = 0; i < SUI_TABS; ++i) {
        CtrPokeTouchRect r = BsTab(i);

        if (STabEnabled(v, i) && UiIn(&r, x, y))
            return SUI_HIT_TAB + i;
    }
    if (d->page == SUI_PAGE_SKILLS && !d->egg && UiIn(&sBsView, x, y))
        return SUI_HIT_IVTOGGLE;
    if (d->page >= SUI_PAGE_MOVES)
        for (int i = 0; i < 4; ++i) {
            CtrPokeTouchRect r = BsMove(i);

            if (d->moves[i] && UiIn(&r, x, y))
                return SUI_HIT_MOVE + i;
        }
    return -1;
}

/* A type's pill, in the small font when `small`. Returns its width. */
static int BsType(int x, int y, const char *name, int type, int small)
{
    uint16_t c = UiTypeColor(type);
    int w = (small ? SmallWidth(name) + 8 : UiTextWidth(name, 1) + 12);

    UiRoundFill(x, y, w, 13, 4, c);
    if (small)
        SmallText(name, x + 4, y - 1, EM_WHITE, c, x + w);
    else
        UiText(name, x + 6, y + 2, EM_WHITE, c, 1, x + w);
    return w;
}

static void BsMonCard(const CtrSummaryUiView *v)
{
    const CtrSummaryView *d = &v->data;
    const uint16_t tone = UI_RGB(238, 218, 186);
    const char *level = d->level;
    char text[24];
    int on = SSwitchEnabled(v), right = sBsMon.x + sBsMon.w - 9;

    TsBgRect(sBsMon.x, sBsMon.y, sBsMon.w, sBsMon.h);
    BmCard(sBsMon.x, sBsMon.y, sBsMon.w, sBsMon.h);
    UiRoundFill(8, 8, 106, 92, 4, BF_CREAM);
    BfDisc(61, 54, 40, tone);                           /* a ball behind the picture, tone on tone */
    Fill(20, 50, 82, 7, BF_CREAM);
    BfDisc(61, 54, 11, BF_CREAM);
    BfDisc(61, 54, 7, tone);
    if (!v->loading && !SPic(v, 29, 24))
        SIcon(v, 29, 24, 2);
    for (int i = 0; i < 2; ++i) {                       /* the Pokemon before and after */
        int y = i ? 80 : 10, held = on && v->pressed == (i ? SUI_HIT_NEXT : SUI_HIT_PREV);

        UiRoundFill(94, y, 18, 18, 4, on ? (held ? BM_PILL_EDGE : BM_CARD_EDGE) : UI_RGB(206, 190, 176));
        LlArrow(99, y + 6, 8, 5, i, EM_WHITE);
    }
    if (v->loading)
        return;
    if (d->egg) {
        UiText(CTR_TR("Egg", "Huevo", "Ei", "Oeuf"), 14, 107, BM_INK, BM_CARD_FACE, 1, right);
        return;
    }
    snprintf(text, sizeof(text), CTR_TR("No.%s", "N.\xC2\xBA%s", "Nr.%s", "N\xC2\xB0%s"), d->dex);
    UiRoundFill(8, 8, SmallWidth(text) + 12, 14, 4, BM_CARD_EDGE);
    SmallText(text, 14, 8, EM_WHITE, BM_CARD_EDGE, 90);
    {
        int st = SStatusIndex(d->status), gender = d->gender[0] == 'M' || d->gender[0] == 'F', w;

        if (st >= 0) {
            w = UiTextWidth(sSStatus[st].label, 1) + 12;
            UiRoundFill(11, 84, w, 13, 4, sSStatus[st].color);
            UiText(sSStatus[st].label, 17, 86, EM_WHITE, sSStatus[st].color, 1, 11 + w);
        }
        Em2Text(d->nickname, 14, 106, BM_INK, BM_CARD_FACE, right - (gender ? 9 : 0) - (d->shiny ? 11 : 0));
        if (gender) {
            static const uint8_t shape[2][9] = {{0x0F, 0x03, 0x05, 0x38, 0x44, 0x44, 0x44, 0x38, 0x00}, {0x1C, 0x22, 0x22, 0x22, 0x1C, 0x08, 0x3E, 0x08, 0x08}};
            const uint8_t *g = shape[d->gender[0] == 'F'];

            for (int row = 0; row < 9; ++row)
                for (int col = 0; col < 7; ++col)
                    if (g[row] & (0x40 >> col))
                        Px(right - 7 + col, 106 + row, d->gender[0] == 'M' ? UI_RGB(64, 112, 216) : UI_RGB(214, 58, 84));
        }
        if (d->shiny)
            UiShinyStar(right - (gender ? 19 : 9), 107);
    }
    while (*level == ' ')
        ++level;
    snprintf(text, sizeof(text), "%s%s", CTR_TR("Lv", "Nv", "Lv", "Nv"), level);
    UiText(text, 14, 121, BM_INK, BM_CARD_FACE, 1, 60);
    snprintf(text, sizeof(text), "%u/%u", d->hpCur, d->hpMax);
    UiTextRight(text, right, 121, d->hpCur ? BM_INK : BL_REDTXT, BM_CARD_FACE, 1);
    {
        int second = strcmp(d->types[0], d->types[1]) != 0 && d->types[1][0];
        int small = second && UiTextWidth(d->types[0], 1) + UiTextWidth(d->types[1], 1) + 27 > 96, x = 13;

        x += BsType(x, 135, d->types[0], d->typeIds[0], small) + 3;
        if (second)
            BsType(x, 135, d->types[1], d->typeIds[1], small);
    }
    LlHpBar(13, 153, 96, d->hpCur, d->hpMax);
}

static void BsTabs(const CtrSummaryUiView *v)
{
    int shown = CtrSummaryUi_Tab(v);

    TsBgRect(120, 6, 194, 22);
    for (int i = 0; i < SUI_TABS; ++i) {
        CtrPokeTouchRect r = BsTab(i);
        int on = shown == i && !v->loading, off = !STabEnabled(v, i), held = v->pressed == SUI_HIT_TAB + i, small = UiTextWidth(sSTabLabel[i], 1) > r.w - 4;
        uint16_t face = BfPillFace(on, held), ink = on ? BL_REDTXT : off ? UI_RGB(222, 110, 106) : EM_WHITE;

        BfPill(r.x, r.y, r.w, r.h, on, held);
        if (small)
            SmallText(sSTabLabel[i], r.x + (r.w - SmallWidth(sSTabLabel[i])) / 2, r.y + 4, ink, face, r.x + r.w);
        else
            UiText(sSTabLabel[i], r.x + (r.w - UiTextWidth(sSTabLabel[i], 1)) / 2, r.y + 7, ink, face, 1, r.x + r.w);
    }
}

static void BsRow(int y, const char *label, const char *value, int rule)
{
    char fit[64];

    UiText(label, BS_X, y, BM_DIM, BM_CARD_FACE, 1, BS_X + 90);
    Em2Fit(value, BS_W - UiTextWidth(label, 1) - 8, fit, sizeof(fit));
    UiTextRight(fit, BS_X + BS_W, y, BM_INK, BM_CARD_FACE, 1);
    if (rule)
        Fill(BS_X, y + 13, BS_W, 1, BM_RULE);
}

/* Words inside the page: in the big font when they fit in `lines`, else in the small one. */
static void BsWords(const char *text, int y, int lines, uint16_t ink)
{
    if (BfLines(text, BS_W) <= lines)
        Em2Wrap(text, BS_X, y, BS_W, lines, 14, ink, BM_CARD_FACE);
    else
        MenuWrap(text, BS_X, y - 4, BS_W, lines * 14 / 11 + 1, 11, ink, BM_CARD_FACE);
}

static void BsInfo(const CtrSummaryView *d)
{
    if (d->egg) {
        UiText(CTR_TR("Egg", "Huevo", "Ei", "Oeuf"), BS_X, 41, BL_REDTXT, BM_CARD_FACE, 1, BS_X + BS_W);
        Fill(BS_X, 54, BS_W, 1, BM_RULE);
        BsWords(d->hatch, 61, 6, BM_INK);
        return;
    }
    BsRow(41, CTR_TR("Species", "Especie", "Spezies", "Esp\xC3\xA8" "ce"), d->species, 1);
    BsRow(60, CTR_TR("Item", "Objeto", "Item", "Objet"), d->item[0] ? d->item : CTR_TR("None", "Ninguno", "Keines", "Aucun"), 1);
    BsRow(79, CTR_TR("Nature", "Naturaleza", "Wesen", "Nature"), d->nature, 1);
    BsRow(98, CTR_TR("Ability", "Habilidad", "F\xC3\xA4higkeit", "Talent"), d->ability, 1);
    BsWords(d->abilityDesc, 118, 3, BM_DIM);
}

/* ---- The hexagon ---- */
/* A corner of it, `r` from the middle: HP on top, then clockwise Attack, Defense, Speed, Sp. Def, Sp. Atk (FireRed's own order is kept elsewhere). */
static void BsCorner(int i, int r, int *x, int *y)
{
    static const int16_t s[6] = {0, 887, 887, 0, -887, -887}, c[6] = {-1024, -512, 512, 1024, 512, -512};
    int vx = s[i] * r, vy = c[i] * r;

    *x = BS_HEX_X + (vx >= 0 ? vx + 512 : vx - 512) / 1024;
    *y = BS_HEX_Y + (vy >= 0 ? vy + 512 : vy - 512) / 1024;
}

static void BsLine(int x0, int y0, int x1, int y1, uint16_t c)
{
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;

    for (;;) {
        Px(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            return;
        if (2 * e >= dy) {
            e += dy;
            x0 += sx;
            if (2 * (e - dy) > dx)
                continue;
        }
        if (2 * e <= dx) {
            e += dx;
            y0 += sy;
        }
    }
}

/* The six-cornered shape with its corners `r[i]` from the middle, filled at a/255. */
static void BsShape(const int r[6], uint16_t colour, int a)
{
    int px[6], py[6];

    for (int i = 0; i < 6; ++i)
        BsCorner(i, r[i], &px[i], &py[i]);
    for (int y = BS_HEX_Y - BS_HEX_R; y <= BS_HEX_Y + BS_HEX_R; ++y) {
        int lo = W, hi = -1;

        for (int i = 0; i < 6; ++i) {                    /* seen from the middle it is one span a row */
            int j = (i + 1) % 6, x;

            if (py[i] == py[j]) {
                if (py[i] != y)
                    continue;
                lo = px[i] < lo ? px[i] : lo;
                hi = px[i] > hi ? px[i] : hi;
                lo = px[j] < lo ? px[j] : lo;
                hi = px[j] > hi ? px[j] : hi;
                continue;
            }
            if ((y < py[i] && y < py[j]) || (y > py[i] && y > py[j]))
                continue;
            x = px[i] + (px[j] - px[i]) * (y - py[i]) / (py[j] - py[i]);
            lo = x < lo ? x : lo;
            hi = x > hi ? x : hi;
        }
        for (int x = lo; x <= hi; ++x)
            EmBlend(x, y, colour, a);
    }
}

static void BsHexagon(const int value[6])
{
    static const uint16_t ring[3] = {UI_RGB(232, 222, 220), UI_RGB(244, 236, 234), UI_RGB(250, 248, 246)};
    int r[6], x[6], y[6];

    for (int k = 0; k < 3; ++k) {
        for (int i = 0; i < 6; ++i)
            r[i] = BS_HEX_R * (3 - k) / 3;
        BsShape(r, ring[k], 255);
    }
    for (int i = 0; i < 6; ++i) {
        int ex, ey;

        BsCorner(i, BS_HEX_R, &ex, &ey);
        BsLine(BS_HEX_X, BS_HEX_Y, ex, ey, UI_RGB(214, 202, 200));
        r[i] = BS_HEX_R * (value[i] < 8 ? 8 : value[i] > 100 ? 100 : value[i]) / 100;
        BsCorner(i, r[i], &x[i], &y[i]);
    }
    BsShape(r, UI_RGB(232, 72, 56), 190);
    for (int i = 0; i < 6; ++i)
        BsLine(x[i], y[i], x[(i + 1) % 6], y[(i + 1) % 6], BL_REDTXT);
    for (int i = 0; i < 6; ++i)
        Fill(x[i] - 1, y[i] - 1, 3, 3, BL_REDTXT);
}

/* The nature's mark beside a number, so that colour is not the only sign: a 5 x 3 arrow up in red or down in blue. */
static void BsNatureMark(int cx, int y, int up)
{
    for (int n = 0; n < 3; ++n) {
        int w = up ? 1 + 2 * n : 5 - 2 * n;

        Fill(cx - w / 2, y + n, w, 1, up ? S_UP : S_DOWN);
    }
}

static void BsStats(const CtrSummaryUiView *v)
{
    /* Around the hexagon, clockwise from the top: HP, Attack, Defense, Speed, Sp. Def, Sp. Atk; `from` is each one's place among the Summary's
     * (HP, Attack, Defense, Sp. Atk, Sp. Def, Speed). */
    static const char *const name[6] = {CTR_TR("HP", "PS", "KP", "PV"), CTR_TR("Attack", "Ataque", "Angriff", "Attaque"), CTR_TR("Defense", "Defensa", "Vert.", "D\xC3\xA9" "fense"), CTR_TR("Speed", "Velocidad", "Init.", "Vitesse"), CTR_TR("Sp. def", "Def. esp.", "Sp. Ver.", "D\xC3\xA9" "f. Sp\xC3\xA9."), CTR_TR("Sp. atk", "At. esp.", "Sp. Ang.", "Att. Sp\xC3\xA9.")};
    static const uint8_t from[6] = {0, 1, 2, 5, 4, 3};
    const CtrSummaryView *d = &v->data;
    int value[6], held = v->pressed == SUI_HIT_IVTOGGLE, level = (int)SDigits(d->level);
    char text[6][16], line[40], fit[20];

    for (int i = 0; i < 6; ++i) {
        int at = from[i];

        if (v->ivView) {
            value[i] = d->iv[at] * 100 / 31;
            snprintf(text[i], sizeof(text[i]), "%u / %u", d->iv[at], d->ev[at]);
        } else {
            int stat = at ? (int)SNumber(d->stats[at - 1], 0) : d->hpMax, top = 360 * level / 100 + (at ? 5 : 10 + level);

            /* Against about the most a very good Pokemon of this level has in that stat. */
            value[i] = top > 0 ? stat * 100 / top : 0;
            snprintf(text[i], sizeof(text[i]), "%d", stat);
        }
    }
    BsHexagon(value);
    for (int i = 0; i < 6; i += 3) {
        int y = i ? 153 : 46, stat = from[i] - 1, left, right;
        int up = stat >= 0 && !d->egg && CtrJudge_NatureRaised(d->natureId) == stat, down = stat >= 0 && !d->egg && CtrJudge_NatureLowered(d->natureId) == stat;

        snprintf(line, sizeof(line), "%.20s  %.10s", name[i], text[i]);
        left = BS_HEX_X - UiTextWidth(line, 1) / 2;
        right = left + UiTextWidth(line, 1);
        UiText(name[i], left, y, up ? S_UP : down ? S_DOWN : BM_DIM, BM_CARD_FACE, 1, 300);
        UiTextRight(text[i], right, y, v->ivView && d->iv[from[i]] >= 31 ? S_PERFECT : up ? S_UP : down ? S_DOWN : BM_INK, BM_CARD_FACE, 1);
        if (up || down)
            BsNatureMark(right + 6, y + 4, up);
    }
    for (int i = 0; i < 4; ++i) {
        static const uint8_t corner[4] = {1, 2, 4, 5};
        int k = corner[i], top = k == 1 || k == 5 ? 68 : 112;

        int stat = from[k] - 1, up = !d->egg && CtrJudge_NatureRaised(d->natureId) == stat, down = !d->egg && CtrJudge_NatureLowered(d->natureId) == stat;
        uint16_t label = up ? S_UP : down ? S_DOWN : BM_DIM, ink = v->ivView && d->iv[from[k]] >= 31 ? S_PERFECT : up ? S_UP : down ? S_DOWN : BM_INK;
        int tw = UiTextWidth(text[k], 1), ax = i < 2 ? 308 - tw - 7 : 126 + tw + 6;

        if (i < 2) {
            UiTextRight(name[k], 308, top, label, BM_CARD_FACE, 1);
            UiTextRight(text[k], 308, top + 12, ink, BM_CARD_FACE, 1);
        } else {
            UiText(name[k], 126, top, label, BM_CARD_FACE, 1, 190);
            UiText(text[k], 126, top + 12, ink, BM_CARD_FACE, 1, 190);
        }
        if (up || down)
            BsNatureMark(ax, top + 16, up);
    }
    UiRoundFill(sBsView.x, sBsView.y, sBsView.w, sBsView.h, 4, held ? BM_PILL_EDGE : BM_CARD_EDGE);
    snprintf(fit, sizeof(fit), "%s", v->ivView ? CTR_TR("Stats", "Stats", "Status", "Stats") : "IV / EV");
    SmallText(fit, sBsView.x + (sBsView.w - SmallWidth(fit)) / 2, sBsView.y + 1, EM_WHITE, held ? BM_PILL_EDGE : BM_CARD_EDGE, sBsView.x + sBsView.w);
    if (v->ivView && !d->egg) {                         /* the verdict on the IVs' total, in the judge's words */
        static const char *const tier[4] = {CTR_TR("Decent", "Correcto", "Solide", "Correct"), CTR_TR("Good", "Bueno", "Gut", "Bon"),
                                            CTR_TR("Very good", "Muy bueno", "Sehr gut", "Tr\xC3\xA8s bon"), CTR_TR("Outstanding", "Excelente", "Hervorragend", "Excellent")};
        int t = CtrJudge_IvTier(d->iv);

        SmallText(tier[t], 308 - SmallWidth(tier[t]), sBsView.y + 1, t == 3 ? S_PERFECT : t == 2 ? UI_RGB(40, 140, 60) : BM_DIM, BM_CARD_FACE, 310);
    } else
        SmallText(d->nature, 308 - SmallWidth(d->nature), sBsView.y + 1, BL_REDTXT, BM_CARD_FACE, 310);
}

/* The four moves, each on its type's colour; in the details the one FireRed's cursor is on has the white edge and the cursor, the others are a shade
 * down; the one being moved keeps a white edge. */
static void BsMoves(const CtrSummaryUiView *v)
{
    const CtrSummaryView *d = &v->data;
    int details = d->page == SUI_PAGE_MOVES_INFO;

    for (int i = 0; i < 4; ++i) {
        CtrPokeTouchRect r = BsMove(i);
        int on = details && d->cursor == i, moving = d->swapping && d->swapCursor == i, x, right = r.x + r.w - 9;
        unsigned pp = SNumber(d->pp[i], 0), max = SNumber(d->pp[i], 1);
        uint16_t c, edge;
        char text[32];

        if (!d->moves[i]) {
            UiRoundFill(r.x, r.y, r.w, r.h, 5, BF_PILL_DARK);
            continue;
        }
        c = UiTypeColor(d->moveTypeIds[i]);
        if (BLuma(c) > 140)
            c = Em2Lerp(c, UI_RGB(0, 0, 0), 44, 255);
        if (v->pressed == SUI_HIT_MOVE + i || (details && !on && !moving))
            c = Em2Lerp(c, UI_RGB(0, 0, 0), 40, 255);
        edge = Em2Lerp(c, UI_RGB(0, 0, 0), 96, 255);
        UiRoundFill(r.x, r.y, r.w, r.h, 5, on || moving ? EM_WHITE : edge);
        UiRoundFill(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 4, c);
        if (on)
            BfCursor(r.x + 7, r.y + 5);
        x = r.x + (on ? 21 : 9);
        snprintf(text, sizeof(text), "PP %u/%u", pp, max);
        UiTextRight(text, right, r.y + 6, max && pp * 4 <= max ? UI_RGB(255, 214, 90) : EM_WHITE, c, 1);
        Em2Text(d->moveNames[i], x, r.y + 6, EM_WHITE, c, right - UiTextWidth(text, 1) - 6);
        BTypePill(r.x + 8, r.y + 17, d->moveTypes[i], c);
        snprintf(text, sizeof(text), "%s %s   %s %s", CTR_TR("Pwr", "Pot", "St\xC3\xA4", "Pui"), d->power[i], CTR_TR("Acc", "Pre", "Gen", "Pr\xC3\xA9"), d->accuracy[i]);
        UiTextRight(text, right, r.y + 19, EM_WHITE, c, 1);
    }
}

static void BsTrainer(const CtrSummaryView *d)
{
    char ribbons[8];
    int y = 41;

    snprintf(ribbons, sizeof(ribbons), "%u", d->ribbons);
    BsRow(y, CTR_TR("OT", "EO", "OT", "DO"), d->ot, 1);
    BsRow(y += 17, CTR_TR("ID No.", "N.\xC2\xBA ID", "ID-Nr.", "N\xC2\xB0 ID"), d->id, 1);
    if (!d->egg) {
        BsRow(y += 17, CTR_TR("Nature", "Naturaleza", "Wesen", "Nature"), d->nature, 1);
        BsRow(y += 17, CTR_TR("Ribbons", "Cintas", "B\xC3\xA4nder", "Rubans"), ribbons, 1);
    }
    y += 19;
    UiText(CTR_TR("Trainer memo", "Notas entrenador", "Trainer-Memo", "M\xC3\xA9mo dresseur"), BS_X, y, BL_REDTXT, BM_CARD_FACE, 1, BS_X + BS_W);
    BsWords(d->memo, y + 15, d->egg ? 2 : 3, BM_INK);
    if (d->egg)
        BsWords(d->hatch, y + 48, 2, BM_DIM);
}

static void BsPage(const CtrSummaryUiView *v)
{
    int tab = CtrSummaryUi_Tab(v);

    TsBgRect(sBsBody.x, sBsBody.y, sBsBody.w, sBsBody.h);
    if (!v->loading && tab == SUI_TAB_MOVES) {
        BsMoves(v);
        return;
    }
    BmCard(sBsBody.x, sBsBody.y, sBsBody.w, sBsBody.h);
    if (v->loading)
        return;
    if (tab == SUI_TAB_STATS && !v->data.egg)
        BsStats(v);
    else if (tab == SUI_TAB_TRAINER)
        BsTrainer(&v->data);
    else
        BsInfo(&v->data);
}

/* Under the band: the EXP on the stats page (the Hidden Power beside the IVs), the move the cursor is on, else what can be done. */
static void BsNote(const CtrSummaryUiView *v)
{
    const CtrSummaryView *d = &v->data;
    int i = d->cursor;
    char text[64];

    BrNoteClear();
    if (v->loading)
        return;
    if (d->page == SUI_PAGE_SKILLS && !d->egg && v->ivView) {
        int x = 14;

        UiText(CTR_TR("Hidden power", "Poder oculto", "Kraftreserve", "Puissance cach\xC3\xA9" "e"), x, BF_NOTE_Y, BL_BAND, BL_WHITE, 1, 250);
        x += BsType(x, 207, d->hpTypeName, d->hpType, 0) + 8;
        snprintf(text, sizeof(text), "%s %u", CTR_TR("Pwr", "Pot", "St\xC3\xA4", "Pui"), d->hpPower);
        UiText(text, x, 209, BF_DIM, BL_WHITE, 1, 250);
    } else if (d->page == SUI_PAGE_SKILLS && !d->egg) {
        long level = SDigits(d->level);
        int pct = SExpPercent(d);

        snprintf(text, sizeof(text), "%s %s", CTR_TR("EXP", "EXP", "EP", "EXP"), d->exp);
        UiText(text, 14, BF_NOTE_Y, BL_BAND, BL_WHITE, 1, 140);
        if (level < 100) {
            snprintf(text, sizeof(text), "%s %s", CTR_TR("To next Lv.", "Para subir", "N\xC3\xA4" "chst. Lv.", "Prochain Nv."), d->nextExp);
            UiTextRight(text, 250, BF_NOTE_Y, BF_DIM, BL_WHITE, 1);
        }
        UiRoundFill(14, 210, 236, 8, 3, UI_RGB(216, 210, 210));
        if (pct > 0)
            UiRoundFill(15, 211, 234 * pct / 100 < 6 ? 6 : 234 * pct / 100, 6, 2, UI_RGB(64, 128, 216));
    } else if (d->page == SUI_PAGE_MOVES_INFO && !d->swapping && i >= 0 && i < 4 && d->moves[i]) {
        const char *again = CTR_TR("Again: move it", "Otro toque: moverlo", "Nochmal: tauschen", "Encore : d\xC3\xA9placer");

        UiText(d->moveNames[i], 14, BF_NOTE_Y, BL_BAND, BL_WHITE, 1, 160);
        SmallText(again, 252 - SmallWidth(again), BF_NOTE_Y - 3, BF_DIM, BL_WHITE, 254);
        BfNoteBody(d->moveDesc, BF_NOTE_Y + 15, BF_NOTE_W);
    } else if (d->page == SUI_PAGE_MOVES_INFO && !d->swapping)
        BfNote(NULL, CTR_TR("Back to the moves", "Volver a los ataques", "Zur\xC3\xBC" "ck zu den Attacken", "Retour aux capacit\xC3\xA9s"));
    else if (d->page == SUI_PAGE_MOVES_INFO && d->swapCursor >= 0 && d->swapCursor < 4)
        BfNote(d->moveNames[d->swapCursor], SHint(v));
    else if (d->egg)
        BfNote(CTR_TR("Egg", "Huevo", "Ei", "Oeuf"), NULL);
    else
        BfNote(d->species, SHint(v));
}

static void BsExit(const CtrSummaryUiView *v)
{
    const CtrSummaryView *d = &v->data;

    BfExit(v->pressed == SUI_HIT_BACK, !v->loading && d->page == SUI_PAGE_MOVES_INFO && d->cursor == 4 ? 2 : 1);
}

static void BsDraw(const CtrSummaryUiView *v)
{
    BfGround(0, 0);
    BsMonCard(v);
    BsTabs(v);
    BsPage(v);
    BsNote(v);
    BsExit(v);
}

static void BsUpdate(const CtrSummaryUiView *old, const CtrSummaryUiView *v, CtrDirtyList *dirty)
{
    const CtrSummaryView *a = &old->data, *b = &v->data;
    int body = SBodyChanged(old, v);

    if (SHeaderChanged(old, v) || a->hpCur != b->hpCur || a->hpMax != b->hpMax || a->serial != b->serial || memcmp(a->types, b->types, sizeof(a->types))) {
        BsMonCard(v);
        BrMark(dirty, &sBsMon);
    }
    if (STabsChanged(old, v)) {
        BsTabs(v);
        CtrDirty_Add(dirty, 120, 6, 314, 28);
    }
    if (body) {
        BsPage(v);
        BrMark(dirty, &sBsBody);
        BsNote(v);
        CtrDirty_Add(dirty, 0, BO_BAND_Y + 8, 260, H);
    }
    if (body || (old->pressed == SUI_HIT_BACK) != (v->pressed == SUI_HIT_BACK)) {
        BsExit(v);
        CtrDirty_Add(dirty, BF_EXIT_X - BF_EXIT_R, BF_EXIT_Y - BF_EXIT_R, BF_EXIT_X + BF_EXIT_R, BF_EXIT_Y + BF_EXIT_R);
    }
}
