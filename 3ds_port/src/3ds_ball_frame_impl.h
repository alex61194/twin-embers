/* The frame every whole-screen Poke Ball view shares (included at the end of 3ds_poketouch.c, before the screens): the red ground down to y 176, the
 * dark band to 183 and the white note under it; the one way back, the round button of the ball on the band; the one cursor, a 9 px Poke Ball; flat
 * cards and pills. A view keeps its own pieces above y 168, so that the button never covers one. */

#define BO_BAND_Y 176
#define BF_EXIT_X 286
#define BF_EXIT_Y 192
#define BF_EXIT_R 22
#define BF_NOTE_Y 190
#define BF_NOTE_W 236
#define BF_CREAM UI_RGB(246, 232, 204)                  /* the plate behind a picture */
#define BF_PILL_DARK UI_RGB(132, 18, 22)                /* a slot with nothing in it */
#define BF_DIM UI_RGB(132, 128, 130)                    /* the words of the note */

#define BM_CARD_EDGE UI_RGB(150, 22, 26)
#define BM_CARD_FACE UI_RGB(250, 250, 248)
#define BM_INK UI_RGB(60, 52, 56)
#define BM_DIM UI_RGB(120, 112, 116)
#define BM_RULE UI_RGB(230, 224, 224)
#define BM_PILL UI_RGB(176, 30, 34)
#define BM_PILL_EDGE UI_RGB(120, 16, 20)
#define BM_PRESSED UI_RGB(222, 218, 218)
#define BM_STRIP UI_RGB(150, 22, 26)
#define BM_STRIP_HI UI_RGB(178, 34, 40)

/* The touch area of the button: a little more than the disc, and clear of everything above y 168. */
static const CtrPokeTouchRect sBfExit = {260, 169, 54, 48};

/* A disc of radius r whose centre is the corner between four pixels: 2r across. */
static void BfDisc(int cx, int cy, int r, uint16_t c)
{
    for (int dy = -r; dy < r; ++dy) {
        int half = r;

        while (half > 0 && (2 * half - 1) * (2 * half - 1) + (2 * dy + 1) * (2 * dy + 1) > 4 * r * r)
            --half;
        if (half > 0)
            Fill(cx - half, cy + dy, 2 * half, 1, c);
    }
}

/* The button of the ball, 2r across: the dark ring, the white key with its fine ring and the red arrow (grey with nowhere to go back to; `on` 2: the
 * cursor of the list is on it, a red key with a white arrow). `glow`: the key lit, as the change of screen flashes it. */
static void BfButton(int cx, int cy, int r, int pressed, int on, int glow)
{
    uint16_t face = glow ? UI_RGB(255, 226, 222) : pressed ? UI_RGB(206, 202, 202) : on == 2 ? BL_REDTXT : BL_WHITE, ink = on == 2 ? EM_WHITE : on ? BL_REDTXT : UI_RGB(190, 186, 188);
    int s = r * 7 / 22;

    BfDisc(cx, cy, r, BL_BAND);
    BfDisc(cx, cy, r - 4, face);
    BfDisc(cx, cy, r - 8, glow ? BL_REDTXT : UI_RGB(190, 186, 188));
    BfDisc(cx, cy, r - 9, face);
    if (glow)
        return;
    for (int i = 0; i < s; ++i)
        Fill(cx - s + i, cy - i, 1, 2 * i + 1, ink);
    Fill(cx, cy - s / 3, s, 2 * (s / 3) + 1, ink);
}

static void BfExit(int pressed, int on)
{
    BfButton(BF_EXIT_X, BF_EXIT_Y, BF_EXIT_R, pressed, on, 0);
}

/* The cursor: a Poke Ball of 9 px (10 with its edge), its top-left corner at (x, y). */
static void BfCursor(int x, int y)
{
    BfDisc(x + 5, y + 5, 5, BL_BAND);
    for (int dy = 1; dy < 9; ++dy)
        for (int dx = 1; dx < 9; ++dx)
            if ((2 * dx - 9) * (2 * dx - 9) + (2 * dy - 9) * (2 * dy - 9) <= 64)
                Px(x + dx, y + dy, dy < 4 ? UI_RGB(232, 56, 44) : dy < 6 ? BL_BAND : EM_WHITE);
    Fill(x + 4, y + 4, 2, 2, EM_WHITE);
}

/* A plate for a picture: a cream disc in a white and a red ring. */
static void BfPlate(int cx, int cy, int r, uint16_t face)
{
    BfDisc(cx, cy, r, BM_PILL);
    BfDisc(cx, cy, r - 1, EM_WHITE);
    BfDisc(cx, cy, r - 2, face);
}

/* A white card with the dark-red edge. */
static void BmCard(int x, int y, int w, int h)
{
    UiRoundFill(x, y, w, h, 5, BM_CARD_EDGE);
    UiRoundFill(x + 2, y + 2, w - 4, h - 4, 4, BM_CARD_FACE);
}

/* The same when it is the chosen one: a white edge with a red line inside. */
static void BfCardChosen(int x, int y, int w, int h, uint16_t face)
{
    UiRoundFill(x, y, w, h, 5, EM_WHITE);
    UiRoundFill(x + 2, y + 2, w - 4, h - 4, 4, BL_REDTXT);
    UiRoundFill(x + 3, y + 3, w - 6, h - 6, 3, face);
}

/* The dark-red strip across the top of a card (inside its edge), with `title` on it in white. */
static void BmStrip(int x, int y, int w, const char *title)
{
    UiRoundFill(x, y, w, 20, 4, BM_STRIP);
    Fill(x, y + 10, w, 10, BM_STRIP);
    UiText(title, x + 10, y + 6, EM_WHITE, BM_STRIP, 1, x + w - 8);
}

static void EmSurface(void);                            /* 3ds_battle_ui_impl.h */

static uint16_t BfPillFace(int on, int pressed)
{
    return on ? (pressed ? BM_PRESSED : BL_WHITE) : (pressed ? BM_CARD_EDGE : BM_PILL);
}

/* A pill with nothing on it: white when chosen, dark red when not, a shade off under a touch. */
static void BfPill(int x, int y, int w, int h, int on, int pressed)
{
    UiRoundFill(x, y, w, h, h < 20 ? 4 : 5, on ? BM_CARD_EDGE : BM_PILL_EDGE);
    UiRoundFill(x + 2, y + 2, w - 4, h - 4, h < 20 ? 3 : 4, BfPillFace(on, pressed));
}

/* The same with its word in the middle; the chosen one with `cursor` has the cursor at its left. */
static void BmPill(const CtrPokeTouchRect *r, const char *label, int chosen, int pressed, int cursor)
{
    char fit[64];
    int tw, x, room = r->w - 8 - (chosen && cursor ? 12 : 0);

    BfPill(r->x, r->y, r->w, r->h, chosen, pressed);
    Em2Fit(label, room, fit, sizeof(fit));
    tw = UiTextWidth(fit, 1);
    x = r->x + (r->w - tw) / 2;
    if (chosen && cursor) {
        if (x < r->x + 18)
            x = r->x + 18;
        BfCursor(r->x + 6, r->y + r->h / 2 - 5);
    }
    UiText(fit, x, r->y + (r->h - UI_TEXT_H) / 2, chosen ? BL_REDTXT : EM_WHITE, BfPillFace(chosen, pressed), 1, r->x + r->w - 2);
}

/* How many lines `text` takes in the big font at `width`. */
static int BfLines(const char *text, int width)
{
    char word[48];
    int lines = 0, x = 0, space = UiTextWidth(" ", 1);

    while (*text) {
        int n = 0, w;

        while (*text == ' ' || *text == '\n')
            ++text;
        while (*text && *text != ' ' && *text != '\n' && n < (int)sizeof(word) - 1)
            word[n++] = *text++;
        word[n] = 0;
        if (!n)
            break;
        w = UiTextWidth(word, 1);
        if (x && x + space + w <= width)
            x += space + w;
        else {
            ++lines;
            x = w;
        }
    }
    return lines;
}

/* The words on the white under the band: two lines of the big font when they fit, three of the small one when they do not. `y` is the capitals' top. */
static void BfNoteBody(const char *text, int y, int width)
{
    if (!text || !text[0])
        return;
    if (BfLines(text, width) <= 2)
        Em2Wrap(text, 14, y, width, 2, 13, BF_DIM, BL_WHITE);
    else
        MenuWrap(text, 14, y - 4, width, 3, 11, BF_DIM, BL_WHITE);
}

static void BfNote(const char *title, const char *body)
{
    if (title && title[0]) {
        char fit[64];

        Em2Fit(title, BF_NOTE_W, fit, sizeof(fit));
        UiText(fit, 14, BF_NOTE_Y, BL_BAND, BL_WHITE, 1, 14 + BF_NOTE_W + 2);
        BfNoteBody(body, BF_NOTE_Y + 15, BF_NOTE_W);
    } else if (body && BfLines(body, BF_NOTE_W) <= 3)
        Em2Wrap(body, 14, BF_NOTE_Y, BF_NOTE_W, 3, 15, BL_BAND, BL_WHITE);
    else if (body)
        MenuWrap(body, 14, BF_NOTE_Y - 4, BF_NOTE_W, 4, 11, BL_BAND, BL_WHITE);
}

/* The ground, and the button when the view has a way back (exitOn: 0 none, 1 off, 2 on). */
static void BfGround(int exitOn, int pressed)
{
    sBallExitR = exitOn ? sBfExit : (CtrPokeTouchRect){0, 0, 0, 0};
    EmSurface();
    TsBallGround(BO_BAND_Y);
    if (exitOn)
        BfExit(pressed, exitOn == 2);
}

/* A thin rail at the right of a list: its thumb over `shown` of `total` from `first`. */
static void BfRail(int x, int y, int h, int first, int shown, int total)
{
    int range = total - shown, thumb = total > 0 ? (h - 2) * shown / total : h - 2;

    if (range <= 0)
        return;
    if (thumb < 16)
        thumb = 16;
    first = first < 0 ? 0 : first > range ? range : first;
    UiRoundFill(x, y, 6, h, 3, BM_PILL_EDGE);
    UiRoundFill(x + 1, y + 1 + (h - 2 - thumb) * first / range, 4, thumb, 2, BL_WHITE);
}
