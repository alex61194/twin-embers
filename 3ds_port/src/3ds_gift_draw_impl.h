/* OPTIONS' Mystery Gift screen in the Poke Ball style (included after 3ds_ball_options_impl.h), on the whole lower screen: four cards with the gift's
 * own picture and NEW or what was taken, the next page's key beside the title, TAKE in the note and the round button to leave; or the wait, or a
 * message. CtrPokeTouch_GiftHit follows this geometry. */
static void FXIcon(const CtrPokeTouchBoxMon *m, int cx, int cy);                    /* 3ds_field_box_impl.h */

static const CtrPokeTouchRect kGiftTake = {170, 186, 84, 21}, kGiftMore = {250, 5, 64, 21}, kGiftOk = {110, 120, 100, 26};

static CtrPokeTouchRect GiftCardRect(int i)
{
    CtrPokeTouchRect r = {(int16_t)(6 + i % 2 * 156), (int16_t)(31 + i / 2 * 69), 152, 66};

    return r;
}

int CtrPokeTouch_GiftHit(const CtrPokeTouchGift *g, int x, int y)
{
    int exit = UiIn(&sBfExit, x, y);

    if (!g->on)
        return -1;
    if (g->state == PT_GIFT_WAIT)
        return exit ? PT_GIFT_HIT_CANCEL : -1;
    if (g->state == PT_GIFT_MESSAGE)
        return exit || UiIn(&kGiftOk, x, y) ? PT_GIFT_HIT_OK : -1;
    for (int i = 0; i < g->count && i < PT_GIFT_ROWS; ++i) {
        CtrPokeTouchRect r = GiftCardRect(i);

        if (UiIn(&r, x, y))
            return PT_GIFT_HIT_CARD + i;
    }
    if (UiIn(&kGiftTake, x, y))
        return g->canTake ? PT_GIFT_HIT_TAKE : -1;
    if (exit)
        return PT_GIFT_HIT_BACK;
    if (g->pages > 1 && UiIn(&kGiftMore, x, y))
        return PT_GIFT_HIT_MORE;
    return -1;
}

static void GiftCard(const CtrPokeTouchGift *g, int i)
{
    CtrPokeTouchRect r = GiftCardRect(i);
    int on = g->sel == i, taken = g->taken[i];
    uint16_t face = g->pressed == PT_GIFT_HIT_CARD + i ? BM_PRESSED : taken ? UI_RGB(236, 228, 226) : BM_CARD_FACE;
    char text[32];

    if (on)
        BfCardChosen(r.x, r.y, r.w, r.h, face);
    else {
        UiRoundFill(r.x, r.y, r.w, r.h, 5, BM_CARD_EDGE);
        UiRoundFill(r.x + 2, r.y + 2, r.w - 4, r.h - 4, 4, face);
    }
    BfPlate(r.x + 29, r.y + 33, 23, BF_CREAM);
    if (g->pokemon[i]) {
        CtrPokeTouchBoxMon mon = {.species = g->value[i], .shiny = g->shiny[i]};

        FXIcon(&mon, r.x + 29, r.y + 33);
    } else
        BItemDraw(g->value[i], r.x + 17, r.y + 21, 1);
    Em2Wrap(g->title[i], r.x + 58, r.y + 8, 88, 2, 13, taken ? BM_DIM : BM_INK, face);
    if (g->pokemon[i])
        snprintf(text, sizeof(text), CTR_TR("Pok\xC3\xA9mon Lv%u", "Pok\xC3\xA9mon Nv%u", "Pok\xC3\xA9mon Lv%u", "Pok\xC3\xA9mon N%u"), (unsigned)g->amount[i]);
    else
        snprintf(text, sizeof(text), CTR_TR("Item x%u", "Objeto x%u", "Item x%u", "Objet x%u"), (unsigned)g->amount[i]);
    SmallText(text, r.x + 58, r.y + 32, BM_DIM, face, r.x + 148);
    if (taken)
        SmallText(CTR_TR("Taken", "Recibido", "Erhalten", "Re\xC3\xA7u"), r.x + 58, r.y + 46, BM_DIM, face, r.x + 148);
    else {
        const char *word = CTR_TR("New", "Nuevo", "Neu", "Nouveau");
        int w = SmallWidth(word) + 12;

        UiRoundFill(r.x + 58, r.y + 47, w, 13, 4, BL_REDTXT);
        SmallText(word, r.x + 64, r.y + 46, EM_WHITE, BL_REDTXT, r.x + 148);
    }
}

static void BallGiftScreen(const CtrPokeTouchView *v)
{
    const CtrPokeTouchGift *g = &v->optGift;
    int list = g->state == PT_GIFT_LIST;

    BfGround(2, g->pressed == PT_GIFT_HIT_BACK || g->pressed == PT_GIFT_HIT_CANCEL);
    BfButton(BF_EXIT_X, BF_EXIT_Y, BF_EXIT_R, g->pressed == PT_GIFT_HIT_BACK || g->pressed == PT_GIFT_HIT_CANCEL, 1, 0);
    UiText(v->bar[0], 14, 10, EM_WHITE, BL_DEEP, 1, 240);
    if (!list) {
        BmCard(24, 44, 272, 112);
        if (g->state == PT_GIFT_WAIT) {
            BfPlate(160, 84, 26, BF_CREAM);
            BItemDraw(4, 148, 72, 1);
            UiText(g->message[0], 160 - UiTextWidth(g->message[0], 1) / 2, 128, BM_INK, BM_CARD_FACE, 1, 292);
            return;
        }
        for (int i = 0; i < 3; ++i)
            UiText(g->message[i], 160 - UiTextWidth(g->message[i], 1) / 2, 58 + i * 19, i ? BM_DIM : BL_REDTXT, BM_CARD_FACE, 1, 292);
        BmPill(&kGiftOk, "OK", 1, g->pressed == PT_GIFT_HIT_OK, 1);
        return;
    }
    if (g->pages > 1) {
        char more[16];

        snprintf(more, sizeof(more), "%d/%d  ", g->page + 1, g->pages);
        BmPill(&kGiftMore, more, 0, g->pressed == PT_GIFT_HIT_MORE, 0);
        for (int k = 0; k < 5; ++k)                     /* the next page: a triangle at the key's right */
            Fill(kGiftMore.x + kGiftMore.w - 16 + k, kGiftMore.y + 6 + k, 1, 9 - 2 * k, EM_WHITE);
    }
    for (int i = 0; i < g->count && i < PT_GIFT_ROWS; ++i)
        GiftCard(g, i);
    if (g->sel < PT_GIFT_ROWS) {
        char fit[64];

        Em2Fit(g->title[g->sel], (g->canTake ? kGiftTake.x : 14 + BF_NOTE_W) - 22, fit, sizeof(fit));
        UiText(fit, 14, BF_NOTE_Y, BL_BAND, BL_WHITE, 1, 14 + BF_NOTE_W);
        UiText(g->canTake ? v->bar[1] : CTR_TR("You already have this gift.", "Este regalo ya lo tienes.", "Dieses Geschenk hast du schon.", "Vous avez d\xC3\xA9j\xC3\xA0 ce cadeau."),
               14, BF_NOTE_Y + 20, BF_DIM, BL_WHITE, 1, 14 + BF_NOTE_W);
    }
    if (g->canTake)
        BmPill(&kGiftTake, CTR_TR("Take", "Recibir", "Nehmen", "Prendre"), 0, g->pressed == PT_GIFT_HIT_TAKE, 0);
}
