/* The lower screen's ember skin (ember_skin.h, made by tools/make_ember_skin.py): the backdrop every screen is drawn on
 * and the pieces of the modern menus drawn over it: raised rounded buttons with a lip (amber when chosen, cream
 * otherwise, violet for going back), the note card, the frame round the GBA picture, the switch, the icons; and the
 * embers that rise slowly over the backdrop. Included by 3ds_poketouch.c after its Px / Fill and the theme. */
#include "ember_skin.h"
#include "ball_icons.h"

static uint16_t TsGet(int x, int y)
{
    return sCanvas[(size_t)x * H + (H - 1 - (size_t)y)];
}

/* The backdrop in the canvas' own order (column by column, bottom up), made the first time it is drawn: a rectangle of
 * it is then a copy per column instead of a lookup per pixel, which every screen pays more than once a redraw. */
static uint16_t sTsBg[W * H];
static int sTsBgReady;
static int sBallFaceOn;                             /* 1 while a battle card is drawn whose face the battle sets (sBallFace, its edge sBallEdge) */
static uint16_t sBallFace, sBallEdge;
static int sBallTypeCard;                           /* 1 while a move card of the Poke Ball style is drawn: BallHomeButton keeps its own palette's colours */
static int sStyleBall;                              /* 1: the Poke Ball style (TsApplyStyle) */
static CtrPokeTouchRect sBallExitR = {238, 146, 76, 38};   /* the exit piece of the whole-screen view shown (it is the view's BACK) */
static int sFlatPieces;                              /* 1 while the battle's or the Summary's screens are drawn: flat pieces, whatever screen came before */
static int sBallFull;                               /* 1: a Poke Ball view of the whole lower screen is up: no HOME layout, no side columns, its own BACK */

static void TsBgPrepare(void)
{
    for (int cx = 0; cx < W; ++cx)
        for (int cy = 0; cy < H; ++cy) {
            uint16_t c;

            if (sStyleBall)     /* a plain red, a little darker towards the bottom */
                c = UI_RGB(228 - cy * 46 / H, 54 - cy * 26 / H, 46 - cy * 14 / H);
            else
                c = EMBER_BG(cx, cy);
            sTsBg[(size_t)cx * H + (H - 1 - (size_t)cy)] = c;
        }
    sTsBgReady = 1;
}

/* While a menu in HOME's layout is drawn over its own floor, the backdrop must not be put back under its pieces. */
static int sKeepBg;

/* The backdrop back over a rectangle. */
static void TsBgRect(int x, int y, int w, int h)
{
    if (sKeepBg)
        return;
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y, x1 = x + w > W ? W : x + w, y1 = y + h > H ? H : y + h;

    if (x0 >= x1 || y0 >= y1)
        return;
    if (!sTsBgReady)
        TsBgPrepare();
    for (int cx = x0; cx < x1; ++cx) {
        size_t at = (size_t)cx * H + (H - (size_t)y1);

        memcpy(sCanvas + at, sTsBg + at, (size_t)(y1 - y0) * sizeof(uint16_t));
    }
}

static void TsBackdrop(void)
{
    TsBgRect(0, 0, W, H);
}

/* `c` over the canvas at (x, y) by a/255. */
static void EmBlend(int x, int y, uint16_t c, int a)
{
    if ((unsigned)x >= W || (unsigned)y >= H || a <= 0)
        return;
    Px(x, y, a >= 255 ? c : UiMix(TsGet(x, y), c, a * 8 / 255));
}

/* The palettes of the raised pieces (the "Llama" mockup, llama2_mockup.html): the glass face, its upper band from g1 to top and the rest
 * from f1 to bottom (3ds_ember2_impl.h's Em2Face), the lip and the outline, the ink of a label and its shadow, the light along the top
 * (hl) and `sd`, the shade of a pressed face's top row. Every piece of the mockup shares one outline, LL_EDGE (its --o). */
typedef struct { uint16_t top, bottom, lip, edge, ink, inkSh, g1, f1, hl, sd; } EmPal;
#define EM_PAL(g1, g2, f1, f2, lip, edge, hl, sd, ink, inkSh) {g2, f2, lip, edge, ink, inkSh, g1, f1, hl, sd}

#define LL_EDGE UI_RGB(42, 34, 56)                  /* the outline of every raised piece of the Llama mockup (--o #2a2238) */
#define EM_DARK UI_RGB(72, 72, 72)                  /* FireRed's text grey and its shadow, on the light pieces (the mockup's .t) */
#define EM_DARK_SH UI_RGB(208, 208, 200)
#define EM_DIM UI_RGB(128, 116, 104)                /* secondary text (the mockup's .d) */
#define EM_WHITE UI_RGB(255, 255, 255)
#define EM_STRIPE UI_RGB(232, 112, 28)
#define EM_GLOW UI_RGB(255, 170, 60)
#define EM2_GLOW UI_RGB(255, 196, 90)               /* the ring round a chosen piece (the mockup's) */
#define EM_VALUE UI_RGB(208, 48, 32)                /* a value on a light piece (the game's red) */
static const EmPal kEmAmber = EM_PAL(UI_RGB(255, 233, 168), UI_RGB(255, 207, 106), UI_RGB(251, 170, 68), UI_RGB(236, 116, 32), UI_RGB(170, 70, 14),
                                    UI_RGB(110, 40, 6), UI_RGB(255, 244, 204), UI_RGB(214, 96, 26), EM_WHITE, UI_RGB(122, 44, 8));
static const EmPal kAscCream = EM_PAL(UI_RGB(255, 255, 255), UI_RGB(255, 253, 244), UI_RGB(250, 244, 226), UI_RGB(236, 226, 198), UI_RGB(184, 168, 136),
                                     LL_EDGE, UI_RGB(255, 255, 255), UI_RGB(218, 205, 184), EM_DARK, EM_DARK_SH);
static EmPal kEmCream = EM_PAL(UI_RGB(255, 255, 255), UI_RGB(255, 253, 244), UI_RGB(250, 244, 226), UI_RGB(236, 226, 198), UI_RGB(184, 168, 136),
                                     LL_EDGE, UI_RGB(255, 255, 255), UI_RGB(218, 205, 184), EM_DARK, EM_DARK_SH);
static const EmPal kAscGrey = EM_PAL(UI_RGB(220, 214, 218), UI_RGB(203, 196, 201), UI_RGB(186, 178, 184), UI_RGB(151, 141, 149), UI_RGB(108, 98, 104),
                                    UI_RGB(70, 60, 68), UI_RGB(236, 230, 234), UI_RGB(138, 128, 136), UI_RGB(133, 122, 130), EM_DARK_SH);
static EmPal kEmGrey = EM_PAL(UI_RGB(220, 214, 218), UI_RGB(203, 196, 201), UI_RGB(186, 178, 184), UI_RGB(151, 141, 149), UI_RGB(108, 98, 104),
                                    UI_RGB(70, 60, 68), UI_RGB(236, 230, 234), UI_RGB(138, 128, 136), UI_RGB(133, 122, 130), EM_DARK_SH);
static const EmPal kEmViolet = EM_PAL(UI_RGB(180, 164, 212), UI_RGB(152, 134, 192), UI_RGB(128, 108, 176), UI_RGB(92, 72, 134), UI_RGB(58, 42, 92),
                                      UI_RGB(30, 22, 52), UI_RGB(212, 200, 236), UI_RGB(78, 60, 116), EM_WHITE, UI_RGB(30, 22, 52));
/* The action colours of the battle menu (blue: the bag, gold: the balls, green: the team, purple: running) and teal (a window's title);
 * each is the mockup's palette of that name, outline LL_EDGE. */
static const EmPal kEmBlue = EM_PAL(UI_RGB(188, 220, 255), UI_RGB(134, 184, 255), UI_RGB(92, 154, 244), UI_RGB(46, 104, 210), UI_RGB(26, 70, 160),
                                    LL_EDGE, UI_RGB(224, 240, 255), UI_RGB(42, 92, 188), EM_WHITE, UI_RGB(14, 36, 96));
static const EmPal kEmGreen = EM_PAL(UI_RGB(204, 244, 184), UI_RGB(148, 222, 128), UI_RGB(102, 198, 96), UI_RGB(44, 154, 72), UI_RGB(26, 110, 46),
                                     LL_EDGE, UI_RGB(232, 255, 224), UI_RGB(42, 138, 64), EM_WHITE, UI_RGB(12, 64, 24));
static const EmPal kEmGold = EM_PAL(UI_RGB(255, 242, 192), UI_RGB(255, 224, 124), UI_RGB(248, 198, 62), UI_RGB(224, 160, 24), UI_RGB(160, 108, 8),
                                    LL_EDGE, UI_RGB(255, 250, 224), UI_RGB(200, 142, 16), EM_WHITE, UI_RGB(96, 60, 4));
static const EmPal kEmPurple = EM_PAL(UI_RGB(230, 216, 255), UI_RGB(198, 172, 255), UI_RGB(168, 136, 242), UI_RGB(122, 88, 222), UI_RGB(82, 56, 160),
                                      LL_EDGE, UI_RGB(242, 234, 255), UI_RGB(108, 76, 200), EM_WHITE, UI_RGB(44, 28, 96));
/* The Llama palettes (the mockup's .fl, .sl, .pb, .pr). Flame is what a chosen piece wears now (kEmAmber stays for the screens not converted yet);
 * slate is CANCEL / BACK / CLOSE; party blue is a party card, party red a fainted one. */
static const EmPal kAscFlame = EM_PAL(UI_RGB(255, 196, 90), UI_RGB(255, 154, 56), UI_RGB(248, 100, 42), UI_RGB(216, 48, 30), UI_RGB(138, 22, 16),
                                     LL_EDGE, UI_RGB(255, 233, 168), UI_RGB(176, 36, 22), EM_WHITE, UI_RGB(122, 20, 16));
static EmPal kEmFlame = EM_PAL(UI_RGB(255, 196, 90), UI_RGB(255, 154, 56), UI_RGB(248, 100, 42), UI_RGB(216, 48, 30), UI_RGB(138, 22, 16),
                                     LL_EDGE, UI_RGB(255, 233, 168), UI_RGB(176, 36, 22), EM_WHITE, UI_RGB(122, 20, 16));
static const EmPal kAscSlate = EM_PAL(UI_RGB(170, 182, 220), UI_RGB(140, 154, 202), UI_RGB(112, 128, 182), UI_RGB(76, 90, 140), UI_RGB(44, 53, 88),
                                     LL_EDGE, UI_RGB(208, 216, 240), UI_RGB(60, 72, 116), EM_WHITE, UI_RGB(32, 38, 63));
static EmPal kEmSlate = EM_PAL(UI_RGB(170, 182, 220), UI_RGB(140, 154, 202), UI_RGB(112, 128, 182), UI_RGB(76, 90, 140), UI_RGB(44, 53, 88),
                                     LL_EDGE, UI_RGB(208, 216, 240), UI_RGB(60, 72, 116), EM_WHITE, UI_RGB(32, 38, 63));
static const EmPal kAscPartyBlue = EM_PAL(UI_RGB(196, 236, 255), UI_RGB(142, 212, 250), UI_RGB(96, 184, 240), UI_RGB(60, 146, 220), UI_RGB(30, 94, 166),
                                         LL_EDGE, UI_RGB(232, 248, 255), UI_RGB(46, 120, 196), EM_WHITE, UI_RGB(24, 74, 134));
static EmPal kEmPartyBlue = EM_PAL(UI_RGB(196, 236, 255), UI_RGB(142, 212, 250), UI_RGB(96, 184, 240), UI_RGB(60, 146, 220), UI_RGB(30, 94, 166),
                                         LL_EDGE, UI_RGB(232, 248, 255), UI_RGB(46, 120, 196), EM_WHITE, UI_RGB(24, 74, 134));
static const EmPal kAscPartyRed = EM_PAL(UI_RGB(255, 208, 200), UI_RGB(248, 164, 152), UI_RGB(232, 124, 116), UI_RGB(200, 80, 80), UI_RGB(138, 44, 48),
                                        LL_EDGE, UI_RGB(255, 232, 228), UI_RGB(170, 62, 64), EM_WHITE, UI_RGB(106, 28, 34));
static EmPal kEmPartyRed = EM_PAL(UI_RGB(255, 208, 200), UI_RGB(248, 164, 152), UI_RGB(232, 124, 116), UI_RGB(200, 80, 80), UI_RGB(138, 44, 48),
                                        LL_EDGE, UI_RGB(255, 232, 228), UI_RGB(170, 62, 64), EM_WHITE, UI_RGB(106, 28, 34));
static const EmPal kEmTeal = EM_PAL(UI_RGB(184, 240, 234), UI_RGB(124, 214, 204), UI_RGB(70, 184, 174), UI_RGB(34, 144, 138), UI_RGB(20, 102, 94),
                                    UI_RGB(10, 58, 54), UI_RGB(220, 255, 250), UI_RGB(30, 128, 120), EM_WHITE, UI_RGB(10, 58, 54));

/* The lower screen's style (OPTIONS > STYLE): 0 Embers, 1 Poke Ball. In Poke Ball the palettes of the four pieces every view shares are
 * swapped for flat ones: a chosen piece is a white pill with red ink, the others dark-red pills with white ink, a disabled one a muted red, and
 * the exit pieces (slate) white with a dark outline; the backdrop is a plain red, no embers. Pieces drawn with their own colours keep them. */
static const EmPal kBallCream = EM_PAL(UI_RGB(204, 40, 44), UI_RGB(200, 38, 42), UI_RGB(198, 36, 40), UI_RGB(192, 32, 36), UI_RGB(150, 22, 26),
                                       UI_RGB(130, 18, 22), UI_RGB(218, 66, 64), UI_RGB(170, 26, 30), EM_WHITE, UI_RGB(120, 16, 20));
static const EmPal kBallFlame = EM_PAL(UI_RGB(255, 255, 255), UI_RGB(252, 252, 250), UI_RGB(248, 248, 246), UI_RGB(240, 240, 238), UI_RGB(206, 200, 200),
                                       UI_RGB(214, 208, 208), UI_RGB(255, 255, 255), UI_RGB(222, 218, 218), UI_RGB(194, 32, 34), UI_RGB(238, 232, 232));
static const EmPal kBallGrey = EM_PAL(UI_RGB(160, 30, 34), UI_RGB(156, 28, 32), UI_RGB(152, 26, 30), UI_RGB(148, 24, 28), UI_RGB(120, 18, 22),
                                      UI_RGB(104, 14, 18), UI_RGB(172, 44, 46), UI_RGB(130, 20, 24), UI_RGB(214, 146, 140), UI_RGB(100, 14, 18));
static const EmPal kBallSlate = EM_PAL(UI_RGB(255, 255, 255), UI_RGB(250, 250, 248), UI_RGB(246, 246, 244), UI_RGB(238, 238, 236), UI_RGB(34, 32, 38),
                                       UI_RGB(34, 32, 38), UI_RGB(255, 255, 255), UI_RGB(220, 216, 216), UI_RGB(44, 40, 44), UI_RGB(236, 232, 232));

/* The colours the Poke Ball views draw with themselves (white card, red ink, pink and hairline on the red). */
#define BL_WHITE UI_RGB(248, 248, 246)
#define BL_REDTXT UI_RGB(194, 32, 34)
#define BL_PINK UI_RGB(252, 204, 198)
#define BL_HAIR UI_RGB(240, 128, 120)
#define BL_DEEP UI_RGB(150, 22, 26)
#define BL_BAND UI_RGB(34, 32, 38)

/* A disc of radius r centred on (cx, cy): one span a row. */
static void TsDisc(int cx, int cy, int r, uint16_t c)
{
    for (int y = cy - r; y <= cy + r; ++y) {
        int dy = y - cy, w = 0;

        while ((w + 1) * (w + 1) + dy * dy <= r * r)
            ++w;
        if (w > 0 || dy == 0)
            UiRoundFill(cx - w, y, 2 * w + 1, 1, 0, c);
    }
}

/* The Poke Ball ground of a whole-screen view: the red backdrop above the band (y .. y + 8, dark), white under it. The band is a plain line: no button at its middle. */
static void TsBallGround(int by)
{
    TsBgRect(0, 0, W, by);
    UiRoundFill(0, by - 1, W, 1, 0, UI_RGB(120, 20, 24));
    UiRoundFill(0, by, W, 8, 0, BL_BAND);
    UiRoundFill(0, by + 8, W, H - by - 8, 0, BL_WHITE);
}

/* Poke Ball party cards: a Pokemon that can fight is a dark-red card with white ink, one that cannot a darker one with muted ink. */
static const EmPal kBallPartyOk = EM_PAL(UI_RGB(204, 40, 44), UI_RGB(200, 38, 42), UI_RGB(198, 36, 40), UI_RGB(192, 32, 36), UI_RGB(150, 22, 26),
                                         UI_RGB(130, 18, 22), UI_RGB(218, 66, 64), UI_RGB(170, 26, 30), EM_WHITE, UI_RGB(120, 16, 20));
static const EmPal kBallPartyOut = EM_PAL(UI_RGB(158, 28, 32), UI_RGB(154, 26, 30), UI_RGB(150, 24, 28), UI_RGB(144, 22, 26), UI_RGB(116, 16, 20),
                                          UI_RGB(100, 12, 16), UI_RGB(170, 42, 44), UI_RGB(126, 18, 22), UI_RGB(226, 168, 162), UI_RGB(96, 12, 16));

static void TsApplyStyle(int ball)
{
    ball = ball != 0;
    if (ball == sStyleBall)
        return;
    sStyleBall = ball;
    kEmCream = ball ? kBallCream : kAscCream;
    kEmFlame = ball ? kBallFlame : kAscFlame;
    kEmGrey = ball ? kBallGrey : kAscGrey;
    kEmSlate = ball ? kBallSlate : kAscSlate;
    kEmPartyBlue = ball ? kBallPartyOk : kAscPartyBlue;
    kEmPartyRed = ball ? kBallPartyOut : kAscPartyRed;
    sTsBgReady = 0;                                 /* the backdrop is made again for the style */
}

/* Rows [y, y + h) of a rounded rectangle, each row the colour `colour[row - r0]` gives (r0 the first row on the canvas). */
static void EmFillRows(int x, int y, int w, int h, int radius, const uint16_t *colour, int r0, int r1)
{
    /* Column by column, the canvas' own order: a row at a time would step a whole column of memory per pixel. A pixel
     * is drawn where its row's corner cut does not reach its column. */
    for (int col = 0; col < w; ++col) {
        int cx = x + col, edgeX = col < w - 1 - col ? col : w - 1 - col, first = r0, last = r1;

        if ((unsigned)cx >= W)
            continue;
        while (first < last && first < 4 && sUiCut[radius][first] > edgeX)
            ++first;
        while (last > first && h - last < 4 && sUiCut[radius][h - last] > edgeX)
            --last;
        uint16_t *p = sCanvas + (size_t)cx * H + (H - 1 - (size_t)(y + first));

        for (int row = first; row < last; ++row)
            *p-- = colour[row - r0];
    }
}

/* Rows [y, y + h) of a rounded rectangle, each row a blend from `top` to `bottom`. */
static void EmGradFill(int x, int y, int w, int h, int radius, uint16_t top, uint16_t bottom)
{
    if (w <= 0 || h <= 0)
        return;
    if (radius > 5)
        radius = 5;
    if (radius * 2 > h)
        radius = h / 2;
    uint16_t colour[H];
    int r0 = y < 0 ? -y : 0, r1 = y + h > H ? H - y : h;

    for (int row = r0; row < r1; ++row)
        colour[row - r0] = UiMix(top, bottom, h > 1 ? row * 8 / (h - 1) : 0);
    EmFillRows(x, y, w, h, radius, colour, r0, r1);
}

/* An outlined piece in one pass: the rounded shape (x, y, w, h) of `radius` in `edge` with, inside it, the shape one pixel in (corners of
 * `inner`) painted row by row from colour[0 .. h - 3] (the inner shape's rows). The same pixels as a UiRoundFill of the outline and then
 * a fill of the inside over it, each painted once, a column at a time. */
static void EmFramedRows(int x, int y, int w, int h, int radius, int inner, uint16_t edge, const uint16_t *colour)
{
    if (w < 3 || h < 3)
        return;
    if (radius > 5)
        radius = 5;
    if (radius * 2 > h)
        radius = h / 2;
    if (radius * 2 > w)
        radius = w / 2;
    if (inner > 5)
        inner = 5;
    if (inner * 2 > h - 2)
        inner = (h - 2) / 2;
    for (int c = 0; c < w; ++c) {
        int cx = x + c, oe = c < w - 1 - c ? c : w - 1 - c, n = 0, ot, ob, ft, fb, lo, hi;
        uint16_t *p;

        if ((unsigned)cx >= W)
            continue;
        while (n < 4 && sUiCut[radius][n] > oe)
            ++n;
        ot = n;
        ob = h - n;
        if (c >= 1 && c <= w - 2) {
            int lx = c - 1, ie = lx < w - 2 - 1 - lx ? lx : w - 2 - 1 - lx;

            n = 0;
            while (n < 4 && sUiCut[inner][n] > ie)
                ++n;
            ft = 1 + n;
            fb = h - 1 - n;
        } else
            ft = fb = ot;
        lo = ot < -y ? -y : ot;
        hi = ob > H - y ? H - y : ob;
        if (hi <= lo)
            continue;
        p = sCanvas + (size_t)cx * H + (H - 1 - (size_t)(y + lo));
        {
            int a = ft < lo ? lo : ft > hi ? hi : ft, b = fb < a ? a : fb > hi ? hi : fb, r = lo;

            for (; r < a; ++r)                      /* the outline above the inside, the inside's rows, the outline below it */
                *p-- = edge;
            for (; r < b; ++r)
                *p-- = colour[r - 1];
            for (; r < hi; ++r)
                *p-- = edge;
        }
    }
}

#include "3ds_ember2_impl.h"

/* The Poke Ball style draws the buttons of HOME's layout flat (3ds_ball_pieces_impl.h): a pill with a dark-red edge, no lip. */
static int BallHomeSkin(void);
static uint16_t BxFaceColour(const EmPal *p);
static uint16_t BxInkColour(const EmPal *p);
static int BallHomeButton(int x, int y, int w, int h, const EmPal *p, int depth, int pressed);

/* A raised piece: the lip `depth` pixels under the face, both outlined; pressed, the face sinks onto the lip. The
 * caller has put the backdrop back under it. Returns where the face starts (for its label). */
static int EmButton(int x, int y, int w, int h, const EmPal *p, int depth, int pressed)
{
    int face = h - depth, fy = pressed ? y + depth : y;

    if (BallHomeSkin())
        return BallHomeButton(x, y, w, h, p, depth, pressed);

    if (!pressed) {
        /* The lip is seen only below the face and in its two bottom corners (and the top rows of its own corners, left of the face's); the
         * rows of the face's edge from its fourth to its fifth from last cover the rest, so they are not painted twice. */
        int s0 = depth > 4 ? depth : 4, s1 = face - 4;

        if (s1 - s0 < 1)
            s0 = s1 = 0;
        UiRoundFillSkip(x, y + depth, w, face, 5, p->edge, s0 - depth, s1 - depth);
        UiRoundFillSkip(x + 1, y + depth + 1, w - 2, face - 2, 4, p->lip, s0 - depth - 1, s1 - depth - 1);
    }
    if (pressed) {
        UiRoundFill(x, fy, w, face, 5, p->edge);
        EmGradFill(x + 1, fy + 1, w - 2, face - 2, 4, p->f1, p->bottom);              /* a pressed face is the lower band only */
        Fill(x + 5, fy + 1, w - 10, 1, p->sd);
        return fy;
    }
    {
        const uint16_t *colour = w >= 3 && face >= 3 ? Em2FaceColours(face - 2, p->g1, p->top, p->f1, p->bottom) : 0;

        if (colour)
            EmFramedRows(x, fy, w, face, 5, 4, p->edge, colour);                        /* the outline and the face, each pixel once */
        else {
            UiRoundFill(x, fy, w, face, 5, p->edge);
            Em2Face(x + 1, fy + 1, w - 2, face - 2, 4, p->g1, p->top, p->f1, p->bottom);
        }
    }
    Fill(x + 5, fy + 1, w - 10, 1, p->hl);                                              /* the light along the top (the mockup has no shade below) */
    return fy;
}

/* The glow round a chosen piece: two rings outside it (the mockup's solid amber ring; its soft halo would leave the 2 px a piece owns). */
static void EmGlowRing(int x, int y, int w, int h)
{
    for (int i = 1; i <= 2; ++i) {
        int a = i == 1 ? 205 : 110;

        for (int cx = x + 3; cx < x + w - 3; ++cx) {
            EmBlend(cx, y - i, EM2_GLOW, a);
            EmBlend(cx, y + h - 1 + i, EM2_GLOW, a);
        }
        for (int cy = y + 3; cy < y + h - 3; ++cy) {
            EmBlend(x - i, cy, EM2_GLOW, a);
            EmBlend(x + w - 1 + i, cy, EM2_GLOW, a);
        }
        EmBlend(x - i + 2, y - i + 2, EM2_GLOW, a / 2);
        EmBlend(x + w - 3 + i, y - i + 2, EM2_GLOW, a / 2);
        EmBlend(x - i + 2, y + h - 3 + i, EM2_GLOW, a / 2);
        EmBlend(x + w - 3 + i, y + h - 3 + i, EM2_GLOW, a / 2);
    }
}

/* The ink of a word on a button drawn with the palette `p`, and its shadow. The flat pills of the Poke Ball style have a face of their own for CANCEL and
 * BACK (near black), a disabled piece (light grey) and the Party's cards (white, pink): the word takes the ink that goes with that face. */
static int EmFlatFace(const EmPal *p)
{
    return BallHomeSkin() && (p == &kEmSlate || p == &kEmGrey || p == &kEmPartyBlue || p == &kEmPartyRed);
}

static uint16_t EmInkOn(const EmPal *p)
{
    return EmFlatFace(p) ? BxInkColour(p) : p->ink;
}

static uint16_t EmInkShOn(const EmPal *p)
{
    return EmFlatFace(p) ? BxFaceColour(p) : p->inkSh;
}

/* The dim ink on a cream card, which is dark red in the Poke Ball style. */
#define EM_CREAM_DIM (sStyleBall ? BL_PINK : EM_DIM)
/* A scroll arrow on a cream button, with somewhere to go and without; the cursor's triangle on a chosen (flame) row, white in the Poke Ball style. */
#define EM_ARROW_ON (sStyleBall ? EM_WHITE : LL_CURSOR)
#define EM_ARROW_OFF(idle) (sStyleBall ? UI_RGB(120, 16, 20) : (idle))
#define EM_CHOSEN_CURSOR (sStyleBall ? BL_REDTXT : EM_WHITE)

/* A label centred across [x, x + w) on a face that starts at `fy` and is `fh` tall. */
static void EmLabel(const char *s, int x, int w, int fy, int fh, const EmPal *p)
{
    int tw = UiTextWidth(s, 1), left = x + (w - tw) / 2;

    if (left < x + 2)
        left = x + 2;       /* a label wider than its button starts at its left edge: cut on the right, not spilled on the left */
    UiText(s, left, fy + (fh - UI_TEXT_H) / 2, EmInkOn(p), EmInkShOn(p), 1, x + w);
}

/* The note card (Em2Note): warm paper with an ember stripe on its left; the text is the caller's. */
static void EmNote(int x, int y, int w, int h)
{
    Em2Note(x, y, w, h);
}

/* The frame round the GBA picture (w x h at x, y): three pixels outside it (Em2Bezel). */
static void EmBezel(int x, int y, int w, int h)
{
    Em2Bezel(x, y, w, h);
}

/* A switch (Em2Switch): a 28x14 track, green and the knob on the right when on, grey with the knob on the left when off. */
static void EmSwitch(int x, int y, int on)
{
    Em2Switch(x, y, on);
}

/* A shortcut's key: its button's letter on a small blue pill, centred at the top of the tile (cx its centre). */
static void EmKeyTab(int cx, int y, const char *letter)
{
    Em2KeyTab(cx, y, letter);
}

/* The sunk well a shortcut's item sits in (the cream well of the mockup; a tile that is off keeps it, the item is greyed). */
static void EmWell(int x, int y, int w, int h, const EmPal *p)
{
    (void)p;
    Em2Well(x, y, w, h, 0);
}

/* One of the column's icons (ember_skin.h), blended onto what is there; dim, it is toned grey. */
static void EmIcon(int icon, int x, int y, int on)
{
    for (int u = 0; u < EMBER_ICON; ++u) {
        if ((unsigned)(x + u) >= W)
            continue;
        for (int v = 0; v < EMBER_ICON; ++v) {
            int a = kEmberIconA[icon][v * EMBER_ICON + u];
            uint16_t c, *p;

            if (!a || (unsigned)(y + v) >= H)
                continue;
            c = Tone(kEmberIcon[icon][v * EMBER_ICON + u], on);
            p = &sCanvas[(size_t)(x + u) * H + (H - 1 - (size_t)(y + v))];
            *p = a >= 255 ? c : UiMix(*p, c, a * 8 / 255);       /* EmBlend, without the checks and the call a pixel */
        }
    }
}

/* One of the Poke Ball style's icons (ball_icons.h), centred at (cx, cy) and blended onto what is there. */
static void BallIcon(int icon, int cx, int cy, int on)
{
    const BallIconArt *art = &kBallIcon[icon];
    int x = cx - art->w / 2, y = cy - art->h / 2;

    for (int u = 0; u < art->w; ++u)
        for (int v = 0; v < art->h; ++v) {
            int a = art->a[v * art->w + u];
            uint32_t over, under;
            uint16_t *p;

            if (!a || (unsigned)(x + u) >= W || (unsigned)(y + v) >= H)
                continue;
            p = &sCanvas[(size_t)(x + u) * H + (H - 1 - (size_t)(y + v))];
            over = Tone(art->px[v * art->w + u], on);
            under = *p;
            a += a >> 3;                                /* 0 to 16; the three channels at once, green apart in the high half */
            over = (over | over << 16) & 0x07E0F81Fu;
            under = (under | under << 16) & 0x07E0F81Fu;
            under = ((over * (uint32_t)a + under * (uint32_t)(16 - a)) >> 4) & 0x07E0F81Fu;
            *p = (uint16_t)(under | under >> 16);
        }
}

/* The embers: a couple of dozen sparks rising slowly over the backdrop, drawn only on pixels that show it (so they
 * pass behind every piece drawn over it) and outside `exclude` (the GBA picture). Each spark remembers the pixels it
 * painted and puts the backdrop back on those still showing its colour. */
#define EM_SPARKS 22
#define EM_SPARKS_LOW 7                     /* LOW: these, moved every EM_LOW_EVERY-th frame by that many steps */
#define EM_LOW_EVERY 3
#define EM_SPARK_PX 9
static struct {
    int ready;
    int frame;
    uint32_t seed;
    struct {
        int32_t x, y, vy;                   /* 16.16 */
        uint16_t phase, step;
        uint8_t big, hue, n;
        int16_t px[EM_SPARK_PX], py[EM_SPARK_PX];
        uint16_t col[EM_SPARK_PX];
    } s[EM_SPARKS];
} sEm;

static uint32_t EmRand(void)
{
    sEm.seed = sEm.seed * 1664525u + 1013904223u;
    return sEm.seed >> 8;
}

static void EmSpawn(int i, int anywhere)
{
    sEm.s[i].x = (int32_t)(EmRand() % W) << 16;
    sEm.s[i].y = (int32_t)(anywhere ? EmRand() % H : H + 2 + EmRand() % 20) << 16;
    sEm.s[i].vy = (int32_t)(0x3000 + EmRand() % 0x7000);           /* 0.19 .. 0.62 px a step */
    sEm.s[i].phase = (uint16_t)EmRand();
    sEm.s[i].step = (uint16_t)(200 + EmRand() % 500);
    sEm.s[i].big = EmRand() % 4 == 0;
    sEm.s[i].hue = (uint8_t)(EmRand() % 3);
}

/* The sway: phase 0..65535 to about -3..3 pixels (16.16). */
static int32_t EmSway(uint16_t phase)
{
    static const int8_t k[16] = {0, 9, 17, 22, 24, 22, 17, 9, 0, -9, -17, -22, -24, -22, -17, -9};

    return (int32_t)k[phase >> 12] * 0x2000;
}

static void EmGrow(CtrDirtyRect *box, int x, int y)
{
    if (x < box->x0) box->x0 = x;
    if (y < box->y0) box->y0 = y;
    if (x + 1 > box->x1) box->x1 = x + 1;
    if (y + 1 > box->y1) box->y1 = y + 1;
}

static void EmPaint(int i, int x, int y, uint16_t c, CtrDirtyRect *box)
{
    if ((unsigned)x >= W || (unsigned)y >= H || sEm.s[i].n >= EM_SPARK_PX || TsGet(x, y) != EMBER_BG(x, y))
        return;
    Px(x, y, c);
    sEm.s[i].px[sEm.s[i].n] = (int16_t)x;
    sEm.s[i].py[sEm.s[i].n] = (int16_t)y;
    sEm.s[i].col[sEm.s[i].n++] = c;
    EmGrow(box, x, y);
}

/* One step of the embers on `canvas`; the rectangles that changed are added to `dirty`. With `on` false the sparks
 * are only taken away. With `low` only EM_SPARKS_LOW of them stay, and a step is made once in EM_LOW_EVERY frames
 * (as long as the others took, so they rise as fast): the lower screen is then touched a third as often. */
static void EmbersStep(uint16_t *canvas, int on, int low, const CtrPokeTouchRect *exclude, CtrDirtyList *dirty)
{
    static const uint8_t hue[3][3] = {{255, 200, 80}, {255, 150, 40}, {255, 96, 32}};

    sCanvas = canvas;
    if (!sEm.ready) {
        sEm.ready = 1;
        sEm.seed = 0x7e3a11u;
        for (int i = 0; i < EM_SPARKS; ++i)
            EmSpawn(i, 1);
    }
    int steps = 1, count = EM_SPARKS;

    if (on && low) {
        steps = EM_LOW_EVERY;
        count = EM_SPARKS_LOW;
        if (++sEm.frame % EM_LOW_EVERY != 0)
            return;
    }
    for (int i = 0; i < EM_SPARKS; ++i) {
        CtrDirtyRect box = {W, H, 0, 0};
        int x, y;

        for (int k = 0; k < sEm.s[i].n; ++k) {
            int px = sEm.s[i].px[k], py = sEm.s[i].py[k];

            if (TsGet(px, py) == sEm.s[i].col[k])
                Px(px, py, EMBER_BG(px, py));
            EmGrow(&box, px, py);
        }
        sEm.s[i].n = 0;
        if (on && i < count) {
            sEm.s[i].y -= sEm.s[i].vy * steps;
            sEm.s[i].phase = (uint16_t)(sEm.s[i].phase + sEm.s[i].step * steps);
            if (sEm.s[i].y < -(4 << 16))
                EmSpawn(i, 0);
            x = (int)((sEm.s[i].x + EmSway(sEm.s[i].phase)) >> 16);
            y = (int)(sEm.s[i].y >> 16);
            if (!(exclude && x >= exclude->x - 2 && x < exclude->x + exclude->w + 2 && y >= exclude->y - 2
                  && y < exclude->y + exclude->h + 2)) {
                /* Brighter low down, where the fire is: the core, and a halo round it. */
                int a = 120 + (y < 0 ? 0 : y > H ? 135 : y * 135 / H);
                const uint8_t *c = hue[sEm.s[i].hue];
                uint16_t core = UI_RGB(255, 236, 170), halo = UI_RGB(c[0], c[1], c[2]);
                int size = sEm.s[i].big ? 2 : 1;
                static const int8_t ring[4][2] = {{-1, 0}, {0, -1}, {1, 0}, {0, 1}};

                for (int v = 0; v < size; ++v)
                    for (int u = 0; u < size; ++u)
                        if ((unsigned)(x + u) < W && (unsigned)(y + v) < H)
                            EmPaint(i, x + u, y + v, UiMix(EMBER_BG(x + u, y + v), core, a * 8 / 256), &box);
                for (int k = 0; k < 4; ++k) {
                    int hx = x + ring[k][0] + (ring[k][0] > 0 ? size - 1 : 0);
                    int hy = y + ring[k][1] + (ring[k][1] > 0 ? size - 1 : 0);

                    if ((unsigned)hx < W && (unsigned)hy < H)
                        EmPaint(i, hx, hy, UiMix(EMBER_BG(hx, hy), halo, a * 4 / 256), &box);
                }
            }
        }
        if (box.x1 > box.x0)
            CtrDirty_Add(dirty, box.x0, box.y0, box.x1, box.y1);
    }
}
