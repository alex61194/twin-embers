/* The Poke Ball OPTIONS on the whole lower screen (included at the end of 3ds_poketouch.c). The pages are the named tabs down the left (a tap on one
 * opens it); their rows, up to seven, are on the white card at the right; under the band the row's note. A row: its label at the left; at the right its
 * value between two small triangles (a tap on the left or the right half of the value steps it back or on), a switch as a track with a knob (the whole
 * value toggles), or the levels side by side (a tap picks one); the chosen row is red with the cursor. The hit zones (CtrPokeTouch_OptionHit,
 * ...Segment, ...HitOptPage, ...OptPageDot) are the same numbers (BO_* in 3ds_poketouch.c). */

static void BallOptRow(const CtrPokeTouchView *v, int i)
{
    int y = BO_ROW_Y + i * BO_ROW_STEP, selected = v->optSelected == i, pressed = v->optPressed == i, zone = pressed ? v->optZone : PT_OPT_ZONE_NONE;
    uint16_t face = selected ? BL_REDTXT : BM_CARD_FACE, ink = selected ? EM_WHITE : BM_INK, dim = selected ? BL_PINK : BM_DIM;
    char fit[48];
    int x = BO_ROW_X + (selected ? 18 : 6), right = BO_VAL_X + BO_VAL_W;

    if (selected)
        UiRoundFill(BO_ROW_X, y, BO_ROW_W, BO_ROW_STEP - 1, 4, BL_REDTXT);
    else if (i && v->optSelected != i - 1)
        Fill(BO_ROW_X + 4, y - 1, BO_ROW_W - 8, 1, BM_RULE);
    if (selected)
        BfCursor(BO_ROW_X + 4, y + 6);
    if (v->optSegCount[i]) {
        int count = v->optSegCount[i] > PT_OPT_SEGS ? PT_OPT_SEGS : v->optSegCount[i], w = BO_VAL_W / count;

        Em2Fit(v->optLabel[i], BO_VAL_X - 4 - x, fit, sizeof(fit));
        UiText(fit, x, y + 6, ink, face, 1, BO_VAL_X);
        for (int k = 0; k < count; ++k) {
            int on = v->optSegValue[i] == k, sx = BO_VAL_X + k * w, tw = UiTextWidth(v->optSegName[i][k], 1);
            uint16_t sb = on ? (selected ? BL_WHITE : BL_REDTXT) : zone == PT_OPT_ZONE_SEG + k ? (selected ? BM_CARD_EDGE : BM_PRESSED) : face;

            if (sb != face)
                UiRoundFill(sx, y + 3, w - 1, 15, 4, sb);
            UiText(v->optSegName[i][k], sx + (w - 1 - tw) / 2, y + 6, on ? (selected ? BL_REDTXT : EM_WHITE) : dim, sb, 1, sx + w);
        }
        return;
    }
    if (v->optSwitch[i]) {
        int on = v->optSwitch[i] == 2, tx = right - 32;
        uint16_t track = on ? (selected ? BL_WHITE : BL_REDTXT) : selected ? BM_CARD_EDGE : UI_RGB(206, 198, 198);

        Em2Fit(v->optLabel[i], tx - 6 - x, fit, sizeof(fit));
        UiText(fit, x, y + 6, ink, face, 1, tx);
        UiRoundFill(tx, y + 4, 30, 13, 5, track);
        TsDisc(on ? tx + 23 : tx + 6, y + 10, 4, on ? (selected ? BL_REDTXT : EM_WHITE) : selected ? BL_PINK : EM_WHITE);
        return;
    }
    {
        int tw, left;
        uint16_t arrow = selected ? EM_WHITE : BL_REDTXT, held = selected ? BL_PINK : BM_CARD_EDGE;
        char label[48];

        Em2Fit(v->optValue[i], BO_VAL_W - 26, fit, sizeof(fit));
        tw = UiTextWidth(fit, 1);
        left = right - 22 - tw;
        Em2Fit(v->optLabel[i], BO_VAL_X - 4 - x, label, sizeof(label));
        UiText(label, x, y + 6, ink, face, 1, BO_VAL_X);
        for (int k = 0; k < 5; ++k) {                   /* a triangle pointing out at each end: small at its point, tall at its base */
            Fill(left + k, y + 10 - k, 1, 2 * k + 1, zone == PT_OPT_ZONE_PREV ? held : arrow);
            Fill(right - 3 - k, y + 10 - k, 1, 2 * k + 1, zone == PT_OPT_ZONE_NEXT ? held : arrow);
        }
        UiText(fit, left + 9, y + 6, selected ? EM_WHITE : BL_REDTXT, face, 1, right - 8);
    }
}

/* The tabs: a page each, the open one white. */
static void BallOptTabs(const CtrPokeTouchView *v)
{
    int count = BallOptTabCount(v->optPageCount), step = BallOptTabStep(count);

    for (int i = 0; i < count; ++i) {
        int on = i == v->optPage, y = BO_CARD_Y + i * step, w = on ? BO_TAB_W + 4 : BO_TAB_W, h = step - 1;
        const char *name = v->optTab[i][0] ? v->optTab[i] : on ? v->optPageName : "";
        char fit[32];

        BfPill(BO_TAB_X, y, w, h, on, on && v->optPagePressed);
        Em2Fit(name, BO_TAB_W - 14, fit, sizeof(fit));
        UiText(fit, BO_TAB_X + 8, y + (h - UI_TEXT_H) / 2, on ? BL_REDTXT : EM_WHITE, BfPillFace(on, 0), 1, BO_TAB_X + w - 3);
    }
}

/* The look rows' preview, in the card under its rows: a light panel with the look's walking picture facing down, its name and the artists
 * behind an ART pill, as many lines as the card holds. */
static void BallLookPanel(const CtrPokeTouchView *v)
{
    const CtrPokeTouchLook *l = &v->optLook;
    int x = BO_ROW_X, y = BO_ROW_Y + v->optCount * BO_ROW_STEP + 4, w = BO_ROW_W, h = BO_CARD_Y + BO_CARD_H - 4 - y;
    int textX = x + 54, right = x + w - 12, lines;
    const char *tag = CTR_TR("Art", "Arte", "Kunst", "Art");
    int pw = UiTextWidth(tag, 1) + 12;

    if (h < 34)
        return;
    UiRoundFill(x, y, w, h, 4, UI_RGB(244, 238, 236));
    if (l->has) {
        static uint8_t pixels[32 * 32];
        uint16_t pal[16];

        for (int py = 0; py < 32; ++py)
            for (int px = 0; px < 32; ++px)
                pixels[py * 32 + px] = (uint8_t)((l->tiles[(py / 8 * 4 + px / 8) * 32 + py % 8 * 4 + px % 8 / 2] >> (px & 1) * 4) & 15);
        for (int i = 0; i < 16; ++i)
            pal[i] = GbaColor(l->palette[i]);
        UiImage(pixels + 2 * 32, pal, 32, 32, 30, x + 12, y + (h - 30) / 2, 1, 1);   /* the first two rows of a person are empty */
    }
    Em2Text(l->name, textX, y + 7, UI_RGB(60, 52, 56), UI_RGB(236, 232, 232), right);
    Fill(textX, y + 22, right - textX, 1, UI_RGB(226, 220, 220));
    lines = h >= 50 ? 2 : 1;
    UiRoundFill(textX, y + 27, pw, 13, 4, UI_RGB(176, 30, 34));
    UiText(tag, textX + 6, y + 29, EM_WHITE, UI_RGB(120, 16, 20), 1, textX + pw);
    Em2Wrap(l->credit, textX + pw + 4, y + 29, right - textX - pw - 4, lines, UI_LINE_H, UI_RGB(110, 104, 108), UI_RGB(236, 232, 232));
}

static void BallJukebox(const CtrPokeTouchView *v);     /* 3ds_ball_jukebox_impl.h */

static void BallOptionsScreen(const CtrPokeTouchView *v)
{
    char body[2 * PT_BAR_LEN + 2];                                      /* both note lines: the second one finishes the sentence */

    snprintf(body, sizeof(body), "%s%s%s", v->bar[1], v->bar[1][0] && v->bar[2][0] ? " " : "", v->bar[2]);
    if (v->optGift.on) {                                /* Mystery Gift has the whole screen */
        BallGiftScreen(v);
        sUiS = &sUiNavy;
        return;
    }
    BfGround(2, v->backPressed);
    if (v->optPad.on) {                                 /* the keypad of the private room's code, in place of the tabs and the rows */
        UiText(v->optPageName, 14, 10, EM_WHITE, BL_DEEP, 1, 200);
        OptPad(v);
    } else {
        BallOptTabs(v);
        BmCard(BO_CARD_X, BO_CARD_Y, BO_CARD_W, BO_CARD_H);
        if (v->optJuke.on)
            BallJukebox(v);
        else
            for (int i = 0; i < v->optCount && i < PT_OPT_MAX; ++i)
                BallOptRow(v, i);
        if (v->optLook.on)
            BallLookPanel(v);
    }
    BfNote(v->bar[0], body);
    sUiS = &sUiNavy;
}
