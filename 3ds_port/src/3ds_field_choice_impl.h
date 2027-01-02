/* A choice of the field in the viewport (3ds_poketouch.h CtrPokeTouchChoice), included at the end of 3ds_poketouch.c
 * after the Bag, whose cards and buttons it shares. A remote for FireRed's menu (a script's multichoice, YES/NO or
 * grid, the PC's menus): its rows as ember buttons, one column (two past five rows, or the grid's own columns) centred
 * on the embers, the cursor's flame with the select ring; the question of the message box in the note. Every word is FireRed's
 * (CtrFieldChoice_*). */

/* The trade's choice of a Pokemon takes the place of the rows while it is on (3ds_field_trade_impl.h, included after the PC box). */
static void FTradeFrame(const CtrPokeTouchView *v);
static int FTradeHit(const CtrPokeTouchView *v, int x, int y);
static void FChatFrame(const CtrPokeTouchView *v);
static void FChatNote(const CtrPokeTouchView *v);
static int FChatHit(const CtrPokeTouchView *v, int x, int y);

static int FChColumns(const CtrPokeTouchChoice *c)
{
    return c->cols > 0 ? c->cols : c->count > 5 ? 2 : 1;
}

static CtrPokeTouchRect FChRow(const CtrPokeTouchChoice *c, int i)
{
    int cols = FChColumns(c), rows = (c->count + cols - 1) / cols, gap = 4;
    int h = rows ? (PT_VIEW_H - 16 - (rows - 1) * gap) / rows : 0;
    int w = cols == 1 ? 184 : (PT_VIEW_W - 16 - (cols - 1) * gap) / cols;
    int x0, y0;

    if (h > 30)
        h = 30;
    x0 = PT_VIEW_X + (PT_VIEW_W - (cols * w + (cols - 1) * gap)) / 2;
    y0 = PT_VIEW_Y + (PT_VIEW_H - (rows * h + (rows - 1) * gap)) / 2;
    CtrPokeTouchRect r = {(int16_t)(x0 + (i % cols) * (w + gap)), (int16_t)(y0 + (i / cols) * (h + gap)),
                          (int16_t)w, (int16_t)h};
    return r;
}

/* ---- Poke Ball: a choice of the field (YES/NO, a multichoice, a grid) on the whole lower screen ----
 * Its rows are pills on the red above the band (the chosen one white with the cursor); the button on the band is the menu's own B (HitBack). Two rows
 * (YES/NO above all) have the question over them on a white card, with the ball of the message at its left; more rows have it in the note. They stay one
 * under the other, as FireRed's UP and DOWN walk them. */
static int FBallChAsk(const CtrPokeTouchChoice *c)
{
    return c->count == 2 && FChColumns(c) == 1 && c->prompt[0];
}

static CtrPokeTouchRect FBallChRowOf(const CtrPokeTouchChoice *c, int i, int small)
{
    int cols = FChColumns(c), rows = (c->count + cols - 1) / cols, gap = 6, ask = FBallChAsk(c), areaTop = ask ? 92 : 6, areaH = ask ? 76 : 162, areaW = small ? 312 : 300;
    int h = rows ? (areaH - (rows - 1) * gap) / rows : 0, w, x0, y0;

    if (h > 46)
        h = 46;
    w = cols == 1 ? 280 : (areaW - (cols - 1) * gap) / cols;
    x0 = (320 - (cols * w + (cols - 1) * gap)) / 2;
    y0 = areaTop + (areaH - (rows * h + (rows - 1) * gap)) / 2;
    CtrPokeTouchRect r = {(int16_t)(x0 + (i % cols) * (w + gap)), (int16_t)(y0 + (i / cols) * (h + gap)), (int16_t)w, (int16_t)h};
    return r;
}

/* A label too wide for its pill beside the cursor (a prize and its price, in two columns): the rows of that menu are a little wider and in the
 * small font, the one FireRed has its prices in. */
#define FBCH_TEXT_X 20                                  /* the first letter of a row at the least: after the cursor */
static int FBallChSmall(const CtrPokeTouchChoice *c)
{
    int room = FBallChRowOf(c, 0, 0).w - 2 * FBCH_TEXT_X;

    for (int i = 0; i < c->count && i < PT_CHOICE_MAX; ++i)
        if (UiTextWidth(c->label[i], 1) > room)
            return 1;
    return 0;
}

static CtrPokeTouchRect FBallChRow(const CtrPokeTouchChoice *c, int i)
{
    return FBallChRowOf(c, i, FBallChSmall(c));
}

static void BallChoiceScreen(const CtrPokeTouchView *v)
{
    const CtrPokeTouchChoice *c = &v->choice;
    int small = FBallChSmall(c), ask = FBallChAsk(c);

    BfGround(2, v->backPressed);
    if (ask) {
        int lines = BfLines(c->prompt, 200);

        lines = lines > 4 ? 4 : lines;
        BmCard(20, 8, 280, 78);
        BfPlate(58, 47, 27, BF_CREAM);
        BItemDraw(4, 46, 35, 1);                        /* FireRed's Poke Ball */
        Em2Wrap(c->prompt, 94, 47 - (15 * lines - 5) / 2, 200, 4, 15, BM_INK, BM_CARD_FACE);
    }
    for (int i = 0; i < c->count && i < PT_CHOICE_MAX; ++i) {
        CtrPokeTouchRect r = FBallChRowOf(c, i, small);
        int on = c->cursor == i, press = c->pressed == PT_CHOICE_HIT_ROW + i, tw = small ? SmallWidth(c->label[i]) : UiTextWidth(c->label[i], 1);
        int tx = r.x + (r.w - tw) / 2 > r.x + FBCH_TEXT_X ? r.x + (r.w - tw) / 2 : r.x + FBCH_TEXT_X;
        uint16_t ink = on ? BL_REDTXT : EM_WHITE, face = BfPillFace(on, press);

        BfPill(r.x, r.y, r.w, r.h, on, press);
        if (on)
            BfCursor(r.x + 7, r.y + r.h / 2 - 5);
        if (small)
            SmallText(c->label[i], tx, r.y + (r.h - 8) / 2 - 3, ink, face, r.x + r.w - 4);
        else
            UiText(c->label[i], tx, r.y + (r.h - UI_TEXT_H) / 2, ink, face, 1, r.x + r.w - 4);
    }
    if (ask)
        BfNote(CTR_TR("Choose an answer", "Elige una respuesta", "W\xC3\xA4hle eine Antwort", "Choisissez une r\xC3\xA9ponse"),
               CTR_TR("Tap it, or use the D-pad and A.", "T\xC3\xB3" "cala, o usa la cruceta y A.", "Tippe sie an oder nutze Kreuz und A.", "Touchez-la ou la croix + A."));
    else
        BfNote(NULL, c->prompt);
    sUiS = &sUiNavy;
}

int CtrPokeTouch_ChoiceHit(const CtrPokeTouchView *v, int x, int y)
{
    const CtrPokeTouchChoice *c = &v->choice;

    if (sStyleBall && c->on && !v->trade.on && !v->chat.on) {
        for (int i = 0; i < c->count && i < PT_CHOICE_MAX; ++i) {
            CtrPokeTouchRect r = FBallChRow(c, i);

            if (UiIn(&r, x, y))
                return PT_CHOICE_HIT_ROW + i;
        }
        return -1;
    }

    if (v->trade.on)
        return c->on ? FTradeHit(v, x, y) : -1;
    if (v->chat.on)
        return c->on ? FChatHit(v, x, y) : -1;
    x -= MENU_SHIFT;                                    /* drawn on the floor of HOME's layout: its rectangles are at (4, 4) */
    y -= MENU_SHIFT;
    if (!c->on)
        return -1;
    for (int i = 0; i < c->count && i < PT_CHOICE_MAX; ++i) {
        CtrPokeTouchRect r = FChRow(c, i);
        if (UiIn(&r, x, y))
            return PT_CHOICE_HIT_ROW + i;
    }
    return -1;
}

static void FChoiceFrame(const CtrPokeTouchView *v)
{
    const CtrPokeTouchChoice *c = &v->choice;

    if (v->trade.on) {
        FTradeFrame(v);
        return;
    }
    if (v->chat.on) {
        FChatFrame(v);
        return;
    }
    EmSurface();
    TsBgRect(PT_VIEW_X - 4, PT_VIEW_Y - 4, PT_VIEW_W + 8, PT_VIEW_H + 8);
    for (int i = 0; i < c->count && i < PT_CHOICE_MAX; ++i) {
        CtrPokeTouchRect r = FChRow(c, i);

        FBLlButton(&r, LlPick(c->cursor == i, &kEmCream), c->label[i], c->pressed == PT_CHOICE_HIT_ROW + i, c->cursor == i);
    }
    sUiS = &sUiNavy;
}

static void FChoiceNote(const CtrPokeTouchView *v, int w)
{
    (void)w;
    EmSurface();
    NoteText(v->choice.prompt, EM_DARK);
    sUiS = &sUiNavy;
}
