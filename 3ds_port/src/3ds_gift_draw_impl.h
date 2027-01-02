/* OPTIONS' Mystery Gift screen on the Poke Ball options (included after 3ds_ball_options_impl.h): where the rows are, four gift cards with
 * NEW or TAKEN, and TAKE, BACK and (past four gifts) the next page under them; or the wait, or a message, with one button. The note under the
 * band says what the chosen one is. CtrPokeTouch_GiftHit follows this geometry. */
#define GF_Y 34
#define GF_STEP 23
#define GF_BTN_Y 130
#define GF_BTN_H 30

static const CtrPokeTouchRect kGiftTake = {8, GF_BTN_Y, 108, GF_BTN_H}, kGiftBack = {122, GF_BTN_Y, 108, GF_BTN_H},
                              kGiftMore = {240, GF_BTN_Y, 72, GF_BTN_H}, kGiftOne = {90, GF_BTN_Y, 140, GF_BTN_H};

static CtrPokeTouchRect GiftCardRect(int i)
{
    CtrPokeTouchRect r = {8, (int16_t)(GF_Y + i * GF_STEP), 304, 21};

    return r;
}

static int GiftIn(CtrPokeTouchRect r, int x, int y)
{
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

int CtrPokeTouch_GiftHit(const CtrPokeTouchGift *g, int x, int y)
{
    if (!g->on)
        return -1;
    if (g->state == PT_GIFT_WAIT)
        return GiftIn(kGiftOne, x, y) ? PT_GIFT_HIT_CANCEL : -1;
    if (g->state == PT_GIFT_MESSAGE)
        return GiftIn(kGiftOne, x, y) ? PT_GIFT_HIT_OK : -1;
    for (int i = 0; i < g->count && i < PT_GIFT_ROWS; ++i)
        if (GiftIn(GiftCardRect(i), x, y))
            return PT_GIFT_HIT_CARD + i;
    if (GiftIn(kGiftTake, x, y))
        return g->canTake ? PT_GIFT_HIT_TAKE : -1;
    if (GiftIn(kGiftBack, x, y))
        return PT_GIFT_HIT_BACK;
    if (g->pages > 1 && GiftIn(kGiftMore, x, y))
        return PT_GIFT_HIT_MORE;
    return -1;
}

static void GiftButton(CtrPokeTouchRect r, const char *label, int pressed, int enabled)
{
    uint16_t face = !enabled ? UI_RGB(120, 18, 22) : pressed ? UI_RGB(240, 224, 224) : BL_WHITE;
    uint16_t ink = enabled ? BL_REDTXT : BL_PINK;
    int tw = UiTextWidth(label, 1);

    UiRoundFill(r.x, r.y, r.w, r.h, 7, BL_BAND);
    UiRoundFill(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 6, face);
    UiText(label, r.x + (r.w - tw) / 2, r.y + (r.h - UI_TEXT_H) / 2, ink, face, 1, r.x + r.w - 3);
}

static void GiftCentre(const char *text, int y, uint16_t ink, uint16_t bg, int left, int right)
{
    int tw = UiTextWidth(text, 1);

    UiText(text, left + (right - left - tw) / 2, y, ink, bg, 1, right);
}

static void BallGiftScreen(const CtrPokeTouchView *v)
{
    const CtrPokeTouchGift *g = &v->optGift;

    if (g->state == PT_GIFT_WAIT) {
        GiftCentre(g->message[0], 74, EM_WHITE, BL_DEEP, 8, 312);
        GiftButton(kGiftOne, CTR_TR("CANCEL", "CANCELAR", "ABBRECHEN", "ANNULER"), g->pressed == PT_GIFT_HIT_CANCEL, 1);
        return;
    }
    if (g->state == PT_GIFT_MESSAGE) {
        UiRoundFill(24, 44, 272, 74, 8, UI_RGB(150, 22, 26));
        UiRoundFill(26, 46, 268, 70, 7, BL_WHITE);
        for (int i = 0; i < 3; ++i)
            GiftCentre(g->message[i], 56 + i * 18, i ? UI_RGB(110, 104, 108) : BL_REDTXT, BL_WHITE, 28, 292);
        GiftButton(kGiftOne, "OK", g->pressed == PT_GIFT_HIT_OK, 1);
        return;
    }
    for (int i = 0; i < g->count && i < PT_GIFT_ROWS; ++i) {
        CtrPokeTouchRect r = GiftCardRect(i);
        int selected = g->sel == i, pressed = g->pressed == PT_GIFT_HIT_CARD + i;
        uint16_t bg = selected || pressed ? BL_WHITE : UI_RGB(120, 18, 22), ink = selected || pressed ? BL_REDTXT : EM_WHITE;
        const char *state = g->taken[i] ? CTR_TR("TAKEN", "RECIBIDO", "ERHALTEN", "RE\xC3\x87U") : CTR_TR("NEW", "NUEVO", "NEU", "NOUVEAU");
        uint16_t pill = g->taken[i] ? UI_RGB(90, 70, 72) : UI_RGB(176, 30, 34);
        int tw = UiTextWidth(state, 1);

        UiRoundFill(r.x, r.y, r.w, r.h, 6, bg);
        if (g->pokemon[i]) {                            /* a ball for a Pokemon, a square for an item */
            TsDisc(r.x + 12, r.y + 10, 6, selected || pressed ? BL_REDTXT : EM_WHITE);
            Fill(r.x + 6, r.y + 10, 13, 1, bg);
        } else
            UiRoundFill(r.x + 7, r.y + 5, 11, 11, 2, ink);
        UiText(g->title[i], r.x + 26, r.y + 6, ink, bg, 1, 238);
        UiRoundFill(244, r.y + 3, 64, 15, 5, pill);
        UiText(state, 244 + (64 - tw) / 2, r.y + 6, EM_WHITE, pill, 1, 308);
    }
    GiftButton(kGiftTake, CTR_TR("TAKE", "RECIBIR", "NEHMEN", "PRENDRE"), g->pressed == PT_GIFT_HIT_TAKE, g->canTake);
    GiftButton(kGiftBack, CTR_TR("BACK", "ATR\xC3\x81S", "ZUR\xC3\x9C" "CK", "RETOUR"), g->pressed == PT_GIFT_HIT_BACK, 1);
    if (g->pages > 1) {
        char more[16];

        snprintf(more, sizeof(more), "%d/%d", g->page + 1, g->pages);
        GiftButton(kGiftMore, more, g->pressed == PT_GIFT_HIT_MORE, 1);
        for (int k = 0; k < 5; ++k)                                 /* the next page: a triangle at the button's right */
            UiRoundFill(kGiftMore.x + kGiftMore.w - 14 + k, kGiftMore.y + 11 + k, 1, 9 - 2 * k, 0, BL_REDTXT);
    }
}
