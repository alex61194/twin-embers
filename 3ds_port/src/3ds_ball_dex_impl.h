/* The Pokedex in the Poke Ball style, on the shared frame (3ds_ball_frame_impl.h): the lists as two cards, the habitats as a grid, an ordered list with
 * the chosen Pokemon standing at its right, a habitat's four Pokemon, and a Pokemon's page (its picture on the grass at the left, its tabs and data at
 * the right). The rectangles are the kbFD* ones of 3ds_field_dex_impl.h, which also finds what a touch hits; the button of the ball closes each. */

/* A white card with a Pokemon standing on the grass in its upper `h` rows (from y + 2): sky, meadow and the darker ground under its feet. */
static void BdGround(int x, int y, int w, int h)
{
    const uint16_t sky = UI_RGB(206, 226, 244), grass = UI_RGB(150, 200, 110), dark = UI_RGB(120, 172, 86);
    int cx = x + w / 2, top = y + h - h / 4, r = w * 2 / 5;

    UiRoundFill(x, y, w, h, 4, sky);
    Fill(x, top, w, y + h - top, grass);
    for (int dx = -r; dx <= r; ++dx) {                   /* the darker patch: a flat ellipse, 7 rows up and down */
        int half = 0;

        while (half < 7 && (half + 1) * (half + 1) * r * r + 49 * dx * dx <= 49 * r * r)
            ++half;
        Fill(cx + dx, y + h - 12 - half, 1, 2 * half + 1, dark);
    }
}

/* The picture standing with its lowest row on `feet`, in the middle of cx: the small ones are low in their box. */
static void BdStand(unsigned species, int cx, int feet)
{
    int slot = FDPicSlot(species), size, low = 0;
    const uint8_t *px;

    if (slot < 0)
        return;
    size = sFDPic[slot].hasBig ? 80 : 64;
    px = sFDPic[slot].hasBig ? sFDPic[slot].big : sFDPic[slot].px;
    for (int i = size * size - 1; i >= 0; --i)
        if (px[i]) {
            low = i / size;
            break;
        }
    UiImage(px, sFDPic[slot].pal, size, size, size, cx - size / 2, feet - low, 1, 1);
}

static void BdNumber(const CtrPokeTouchDexMon *m, int x, int y)
{
    char no[12];

    FDNumber(m->number, no, sizeof(no));
    UiRoundFill(x, y, SmallWidth(no) + 12, 14, 4, BM_CARD_EDGE);
    SmallText(no, x + 6, y, EM_WHITE, BM_CARD_EDGE, x + SmallWidth(no) + 12);
}

/* The one or two types, in the middle of `w`; side by side when they fit, else in the small font. */
static void BdTypes(const CtrPokeTouchDex *d, int x, int w, int y)
{
    int two = d->type[1] >= 0, small, total;

    if (d->type[0] < 0)
        return;
    total = UiTextWidth(d->typeName[0], 1) + 12 + (two ? UiTextWidth(d->typeName[1], 1) + 15 : 0);
    small = total > w;
    if (small)
        total = SmallWidth(d->typeName[0]) + 8 + (two ? SmallWidth(d->typeName[1]) + 11 : 0);
    x += (w - total) / 2;
    x += BsType(x, y, d->typeName[0], d->type[0], small) + 3;
    if (two)
        BsType(x, y, d->typeName[1], d->type[1], small);
}

/* A key with an arrow (dir: 0 up, 1 down, 2 left, 3 right), its arrow faint with nowhere to go. */
static void BdArrow(const CtrPokeTouchRect *r, int dir, int on, int pressed)
{
    int vert = dir < 2, aw = vert ? 8 : 6, ah = vert ? 5 : 10;

    BfPill(r->x, r->y, r->w, r->h, 0, on && pressed);
    LlArrow(r->x + (r->w - aw) / 2, r->y + (r->h - ah) / 2, aw, ah, dir, on ? EM_WHITE : UI_RGB(222, 84, 80));
}

static void BdMenu(const CtrPokeTouchDex *d)
{
    int tab = FDTabShown(d), first, count, pages;

    for (int i = 0; i < 3; ++i)
        BmPill(&kbFDTab[i], CtrUiText(sFDTabLabel[i]), tab == i, d->pressed == PT_DEX_HIT_TAB + i, 0);
    if (tab == 0) {
        int n = FDSectionRows(d, 0, &first);

        for (int i = 0; i < n && i < 2; ++i) {
            CtrPokeTouchRect r = FDListCard(d, i, n);
            int row = first + i, on = d->menuCursor == row, nat = d->menu[row].id == PT_DEX_ID_NATIONAL, all = nat ? 386 : 151, bar;
            char label[24], text[8];

            if (on)
                BfCardChosen(r.x, r.y, r.w, r.h, BM_CARD_FACE);
            else
                BmCard(r.x, r.y, r.w, r.h);
            if (d->pressed == PT_DEX_HIT_ITEM + row)
                UiRoundFill(r.x + 3, r.y + 3, r.w - 6, r.h - 6, 3, BM_PRESSED);
            FDCardLabel(d, row, label, sizeof(label));
            UiRoundFill(r.x + 3, r.y + 3, r.w - 6, 20, 3, on ? BL_REDTXT : BM_STRIP);
            Fill(r.x + 3, r.y + 13, r.w - 6, 10, on ? BL_REDTXT : BM_STRIP);
            if (on)
                BfCursor(r.x + 9, r.y + 8);
            UiText(label, r.x + (on ? 24 : 12), r.y + 9, EM_WHITE, on ? BL_REDTXT : BM_STRIP, 1, r.x + r.w - 6);
            FDIconDraw(d->menu[row].id, r.x + (r.w - 64) / 2, r.y + 28, 1);
            Fill(r.x + 10, r.y + 82, r.w - 20, 1, BM_RULE);
            UiText(CtrUiText(UIS_DEX_SEEN), r.x + 12, r.y + 89, BM_DIM, BM_CARD_FACE, 1, r.x + r.w - 30);
            snprintf(text, sizeof(text), "%u", d->seen[nat]);
            UiTextRight(text, r.x + r.w - 12, r.y + 89, BM_INK, BM_CARD_FACE, 1);
            UiText(CtrUiText(UIS_DEX_OWNED), r.x + 12, r.y + 104, BM_DIM, BM_CARD_FACE, 1, r.x + r.w - 30);
            snprintf(text, sizeof(text), "%u", d->owned[nat]);
            UiTextRight(text, r.x + r.w - 12, r.y + 104, BL_REDTXT, BM_CARD_FACE, 1);
            bar = (r.w - 24) * (d->owned[nat] > all ? all : d->owned[nat]) / all;
            UiRoundFill(r.x + 12, r.y + 119, r.w - 24, 7, 3, BM_RULE);
            if (bar > 0)
                UiRoundFill(r.x + 12, r.y + 119, bar < 7 ? 7 : bar, 7, 3, BL_REDTXT);
        }
        return;
    }
    FDGridPage(d, tab, &first, &count, &pages);
    for (int i = 0; i < count; ++i) {
        CtrPokeTouchRect r = FDGridCard(i);
        int row = first + i, locked = d->menu[row].locked, on = d->menuCursor == row, held = d->pressed == PT_DEX_HIT_ITEM + row;
        char label[24], cut[24];

        BfPill(r.x, r.y, r.w, r.h, on, held);
        if (locked && !on)
            UiRoundFill(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 4, BF_PILL_DARK);
        FDIconDraw(d->menu[row].id, r.x + (r.w - 64) / 2, r.y + 3, !locked);
        FDCardLabel(d, row, label, sizeof(label));
        Em2Fit(label, r.w - (on ? 22 : 6), cut, sizeof(cut));
        UiText(cut, r.x + (r.w - UiTextWidth(cut, 1)) / 2 + (on ? 6 : 0), r.y + 52, on ? BL_REDTXT : locked ? UI_RGB(222, 110, 106) : EM_WHITE, on ? BfPillFace(1, held) : locked ? BF_PILL_DARK : BfPillFace(0, held), 1, r.x + r.w);
        if (on)
            BfCursor(r.x + 5, r.y + 51);
    }
    if (pages > 1) {
        int start, at;

        FDSectionRows(d, tab, &start);
        at = (first - start) / FD_GRID_PAGE;
        BdArrow(&kbFDGridUp, 0, at > 0, d->pressed == PT_DEX_HIT_UP);
        BdArrow(&kbFDGridDown, 1, at < pages - 1, d->pressed == PT_DEX_HIT_DOWN);
    }
}

static void BdList(const CtrPokeTouchDex *d)
{
    static const CtrUiString kOrder[6] = {UIS_DEX_KANTO, UIS_DEX_ATOZ, UIS_DEX_TYPE, UIS_DEX_LIGHTEST, UIS_DEX_SMALLEST, UIS_DEX_NATIONAL};
    const CtrPokeTouchRect *h = &kbFDListHead, *s = &kbFDSide;
    char text[40];

    UiText(CtrUiText(kOrder[d->order < 6 ? d->order : 0]), h->x + 8, h->y + 5, EM_WHITE, BL_DEEP, 1, h->x + h->w);
    if (d->order == 0 || d->order == 5) {
        int nat = d->order == 5, x = h->x + h->w - 4;

        snprintf(text, sizeof(text), "%u", d->owned[nat]);
        UiTextRight(text, x, h->y + 5, EM_WHITE, BL_DEEP, 1);
        x -= UiTextWidth(text, 1) + 13;
        BfCursor(x, h->y + 4);                          /* the caught ones: the little ball the rows have */
        snprintf(text, sizeof(text), "%s %u", CtrUiText(UIS_DEX_SEEN), d->seen[nat]);
        UiTextRight(text, x - 8, h->y + 5, BL_PINK, BL_DEEP, 1);
    }
    for (int i = 0; i < PT_DEX_ROWS; ++i) {
        CtrPokeTouchRect r = FDListRow(i);
        int index = d->listFirst + i, on = index == d->listCursor, held = d->pressed == PT_DEX_HIT_ROW + i;
        const CtrPokeTouchDexMon *m = &d->row[i];
        uint16_t face = BfPillFace(on, held);

        if (index >= d->listCount)
            break;
        BfPill(r.x, r.y, r.w, r.h, on, held);
        if (on)
            BfCursor(r.x + 7, r.y + r.h / 2 - 5);
        snprintf(text, sizeof(text), "%03u", m->number > 999 ? 999 : m->number);
        UiText(text, r.x + 23, r.y + (r.h - UI_TEXT_H) / 2, on ? UI_RGB(226, 118, 110) : UI_RGB(240, 150, 144), face, 1, r.x + 50);
        UiText(m->flags & 1 ? m->name : "-----", r.x + 47, r.y + (r.h - UI_TEXT_H) / 2, on ? BL_REDTXT : EM_WHITE, face, 1, r.x + r.w - 18);
        if (m->flags & 2)
            BfCursor(r.x + r.w - 17, r.y + r.h / 2 - 5);
    }
    if (d->listCount > PT_DEX_ROWS) {
        BdArrow(&kbFDListUp, 0, d->listFirst > 0, d->pressed == PT_DEX_HIT_UP);
        BdArrow(&kbFDListDown, 1, d->listFirst + PT_DEX_ROWS < d->listCount, d->pressed == PT_DEX_HIT_DOWN);
    }
    BmCard(s->x, s->y, s->w, s->h);
    BdGround(s->x + 2, s->y + 2, s->w - 4, 110);
    if (d->sel.flags & 1)
        BdStand(d->sel.species, s->x + s->w / 2, s->y + 103);
    BdNumber(&d->sel, s->x + 2, s->y + 2);
    Em2Fit(d->sel.flags & 1 ? d->sel.name : "-----", s->w - 10, text, sizeof(text));
    UiText(text, s->x + (s->w - UiTextWidth(text, 1)) / 2, s->y + 120, BM_INK, BM_CARD_FACE, 1, s->x + s->w);
    BdTypes(d, s->x + 4, s->w - 8, s->y + 140);
}

static void BdCategory(const CtrPokeTouchDex *d)
{
    for (int i = 0; i < d->slots && i < 4; ++i) {
        CtrPokeTouchRect r = FDSlot(i);
        const CtrPokeTouchDexMon *m = &d->mon[i];
        int on = i == d->slot, w;
        char label[40], cut[40];

        if (on)
            BfCardChosen(r.x, r.y, r.w, r.h, BM_CARD_FACE);
        else
            BmCard(r.x, r.y, r.w, r.h);
        BdGround(r.x + 3, r.y + 3, r.w - 6, r.h - 6);
        if (m->flags & 1)
            BdStand(m->species, r.x + r.w / 2, r.y + 70);
        snprintf(label, sizeof(label), "%03u %s", m->number > 999 ? 999 : m->number, m->flags & 1 ? m->name : "-----");
        Em2Fit(label, r.w - 30, cut, sizeof(cut));
        w = UiTextWidth(cut, 1) + 14 + (on ? 12 : 0);
        UiRoundFill(r.x + (r.w - w) / 2, r.y + r.h - 20, w, 17, 4, on ? BL_REDTXT : BM_CARD_EDGE);
        if (on)
            BfCursor(r.x + (r.w - w) / 2 + 4, r.y + r.h - 17);
        UiText(cut, r.x + (r.w - w) / 2 + (on ? 19 : 7), r.y + r.h - 16, EM_WHITE, on ? BL_REDTXT : BM_CARD_EDGE, 1, r.x + r.w);
        if (m->flags & 2)
            BfCursor(r.x + 7, r.y + 7);
    }
    BdArrow(&kbFDPrev, 2, d->canPrev, d->pressed == PT_DEX_HIT_PREV);
    BdArrow(&kbFDNext, 3, d->canNext, d->pressed == PT_DEX_HIT_NEXT);
}

/* A Pokemon's page. The keys over the data are 22 tall: the data, then what FireRed's page opens (the map of where it lives, its cry). */
static void BdPage(const CtrPokeTouchDex *d)
{
    static const CtrPokeTouchRect data = {134, 6, 58, 22};
    char text[40];
    int top = d->added ? 6 : 32;

    BmCard(6, 6, 124, 162);
    BdGround(8, 8, 120, 110);
    BdStand(d->sel.species, 68, 109);
    BdNumber(&d->sel, 8, 8);
    BfDisc(115, 21, 11, EM_WHITE);
    FDFootprint(d->sel.species, 107, 13);
    Em2Fit(d->sel.name, 112, text, sizeof(text));
    UiText(text, 68 - UiTextWidth(text, 1) / 2, 123, BM_INK, BM_CARD_FACE, 1, 128);
    Em2Fit(d->sel.flags & 2 ? d->kind : "?????", 112, text, sizeof(text));
    UiText(text, 68 - UiTextWidth(text, 1) / 2, 137, BM_DIM, BM_CARD_FACE, 1, 128);
    BdTypes(d, 10, 116, 151);
    if (!d->added) {
        BmPill(&data, CTR_TR("Data", "Datos", "Daten", "Infos"), 1, 0, 0);
        BmPill(&kbFDArea, CtrUiText(UIS_DEX_AREA), 0, d->pressed == PT_DEX_HIT_AREA, 0);
        BmPill(&kbFDCry, CtrUiText(UIS_DEX_CRY), 0, d->pressed == PT_DEX_HIT_CRY, 0);
    }
    BmCard(134, top, 180, 168 - top);
    UiText(CtrUiText(UIS_DEX_HT), 144, top + 10, BM_DIM, BM_CARD_FACE, 1, 200);
    FDHeight(d, text, sizeof(text));
    UiTextRight(text, 304, top + 10, BM_INK, BM_CARD_FACE, 1);
    Fill(144, top + 23, 160, 1, BM_RULE);
    UiText(CtrUiText(UIS_DEX_WT), 144, top + 29, BM_DIM, BM_CARD_FACE, 1, 200);
    FDWeight(d, text, sizeof(text));
    UiTextRight(text, 304, top + 29, BM_INK, BM_CARD_FACE, 1);
    Fill(144, top + 42, 160, 1, BM_RULE);
    if (d->desc[0] && BfLines(d->desc, 160) <= 6)
        Em2Wrap(d->desc, 144, top + 49, 160, 6, 14, BM_INK, BM_CARD_FACE);
    else
        MenuWrap(d->desc, 144, top + 45, 160, 7, 12, BM_INK, BM_CARD_FACE);
}

static void BallDexScreen(const CtrPokeTouchView *v)
{
    const CtrPokeTouchDex *d = &v->dex;
    int close = d->state == PT_DEX_STATE_MENU && d->menuCursor >= 0 && d->menuCursor == FDCancelRow(d);
    char title[40], body[96];
    const char *entry;

    FDexNoteWords(d, title, sizeof(title), body, sizeof(body), &entry);
    if (entry)                                          /* the entry itself is on the card */
        BmFrame(NULL, d->sel.name, d->sel.flags & 2 ? CTR_TR("Area: where it lives. Cry: how it sounds.", "\xC3\x81rea: d\xC3\xB3nde vive. Grito: c\xC3\xB3mo suena.", "Gebiet: wo es lebt. Ruf: wie es klingt.", "Zone : son habitat. Cri : sa voix.")
                                                    : CTR_TR("Catch it to learn more about it.", "Capt\xC3\xBAralo para saber m\xC3\xA1s de \xC3\xA9l.", "Fange es, um mehr zu erfahren.", "Capturez-le pour en savoir plus."), 1, v->backPressed, v->backEnabled);
    else
        BmFrame(NULL, title, body, 1, v->backPressed, v->backEnabled);
    if (close)
        BfExit(v->backPressed, 2);
    if (d->state == PT_DEX_STATE_MENU)
        BdMenu(d);
    else if (d->state == PT_DEX_STATE_LIST)
        BdList(d);
    else if (d->state == PT_DEX_STATE_CATEGORY)
        BdCategory(d);
    else if (d->state == PT_DEX_STATE_PAGE)
        BdPage(d);
    sUiS = &sUiNavy;
}
