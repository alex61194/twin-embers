/* The battle screen (3ds_battle_ui_impl.h) through the production renderer with synthetic game bridges.
 *
 * Every state of the controller (actions, moves, targets, Safari, Bag with its menu and message, Party with its modals)
 * is drawn; each press, cursor move and state change must leave the canvas exactly as a full redraw would (the dirty
 * rectangles are complete); the screen is the PokeTouch red (no navy of the shared theme remains in it) and the buttons'
 * hit areas answer to the same points as before. No ROM-derived data: the font is blank unless BATTLE_UI_FONT names
 * a 256x64-byte glyph file (a local viewing aid), and BATTLE_UI_OUT names a directory for one PPM per state.
 *
 * usage: battle_ui_render_test [print-hits] */
#include <assert.h>
#ifndef PT_SOURCE
#define PT_SOURCE "3ds_poketouch.c"
#endif
#include PT_SOURCE
#include "3ds_text_case_views.h"   /* the game names in proper case, as 3ds_bottom.c gives them */
#include <math.h>

static uint8_t font[256 * 64];
const uint8_t *CtrTwinFontData(void) { return font; }
static uint8_t fontWidths[256];   /* the game font's widths with BATTLE_UI_WIDTHS (a viewing aid); else a fixed 6 */
unsigned CtrTwinFontWidth(unsigned code) { return code < 256 && fontWidths[code] ? fontWidths[code] : 6; }
const uint8_t *CtrTwinJapaneseGlyph(unsigned code, uint8_t out[64]) { (void)code; memset(out, 0, 64); return out; }
unsigned CtrTwinJapaneseFontWidth(unsigned code) { (void)code; return 8; }
static uint8_t smallFont[256 * 32], smallWidth[256];
const uint8_t *CtrTwinSmallFontData(void) { return smallFont; }
unsigned CtrTwinSmallFontWidth(unsigned code) { return code < 256 && smallWidth[code] ? smallWidth[code] : 5; }
#ifndef BATTLE_UI_EXTERNAL_LOAD
/* The pack's two item icons, synthesised: a literal-only GBA LZ stream of 24x24 4bpp tiles (3x3) and of a palette, so
 * the full-size icon path runs without game data. With BATTLE_UI_NO_PACK nothing is found and the fallbacks draw. */
int gNoPack;
void *CtrData_Load(const char *path, uint32_t *len)
{
    uint8_t raw[288];
    int palette = strstr(path, "icon_palettes/") != NULL;
    unsigned size = palette ? 32u : 288u;
    uint8_t *out;
    unsigned pos = 4;

    if (gNoPack || !strstr(path, "graphics/items/icon"))
        return NULL;
    memset(raw, 0, sizeof(raw));
    if (palette) {
        raw[2] = 0xff; raw[3] = 0x03;               /* index 1: green */
    } else {
        for (unsigned i = 0; i < 288; ++i)
            raw[i] = (uint8_t)((i % 32) < 16 ? 0x11 : 0x00);   /* stripes, so tile order shows */
        raw[0] = 0x21;                              /* the very first pixel: index 1, the second 2 */
    }
    *len = 4 + size + (size + 7) / 8;
    out = malloc(*len);
    assert(out);
    out[0] = 0x10; out[1] = (uint8_t)size; out[2] = (uint8_t)(size >> 8); out[3] = 0;
    for (unsigned i = 0; i < size; ++i) {
        if (!(i % 8)) out[pos++] = 0;
        out[pos++] = raw[i];
    }
    return out;
}
#endif
int CtrPokeTouch_DexMonPic(unsigned species, unsigned char *tiles, unsigned short *palette)
{ (void)species; (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_DexMonPic80(unsigned species, unsigned char *pixels, unsigned short *palette)
{ (void)species; (void)pixels; (void)palette; return 0; }
int CtrPokeTouch_DexMenuIcon(int id, unsigned char *tiles, unsigned short *palette)
{ (void)id; (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_DexFootprint(unsigned species, unsigned char *bits)
{ (void)species; (void)bits; return 0; }
int CtrPokeTouch_DexCaughtMarker(unsigned char *tiles, unsigned short *palette)
{ (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_CardTrainerPic(unsigned char *tiles, unsigned short *palette)
{ (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_CardBadges(unsigned char *tiles, unsigned short *palette)
{ (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_MonIcon(unsigned species, unsigned personality, int egg, unsigned char *tiles, unsigned short *palette)
{
    (void)species; (void)personality; (void)egg; (void)tiles; (void)palette;
    return 0;
}
int CtrPokeTouch_ItemIcon(unsigned item, unsigned char *tiles, unsigned short *palette)
{
    memset(tiles, 0x11, 288); memset(palette, 0, 32);
    palette[1] = item == 1 ? 31 : item == 2 ? 31 << 5 : 31 << 10;
    return item != 0;
}
int CtrPokeTouch_MapArt(int group, uint16_t *map, uint8_t *tiles, uint16_t *pal, uint16_t *bgMap, uint8_t *bgTiles)
{ (void)group; (void)map; (void)tiles; (void)pal; (void)bgMap; (void)bgTiles; return 0; }
int CtrPokeTouch_MapPlayerIcon(uint8_t *tiles, uint16_t *pal) { (void)tiles; (void)pal; return 0; }
int CtrPokeTouch_MarkShape(int mark, unsigned char *indexes) { (void)mark; (void)indexes; return 0; }
int CtrPokeTouch_MapCursorIcon(uint8_t *tiles, uint16_t *pal) { (void)tiles; (void)pal; return 0; }
void CtrPokeTouch_MonIconShiny(unsigned species, unsigned personality, unsigned short *palette)
{ (void)species; (void)personality; (void)palette; }
int CtrBottomParty_Icon(int slot, unsigned char *tiles, unsigned short *pal)
{
    /* A flat 32x32 icon in the slot's own colour, so the plate and the faint tone are visible. */
    memset(tiles, 0x11, 512); memset(pal, 0, 32);
    pal[1] = (unsigned short)((slot * 5 + 6) | (31 - slot * 4) << 5 | (slot * 3) << 10);
    return 1;
}

int CtrBottomParty_ShowcaseIcon(int card, unsigned char *tiles, unsigned short *pal)
{
    /* The partner's cards (odd) in another colour than the player's, so the two columns tell apart. */
    memset(tiles, 0x11, 512); memset(pal, 0, 32);
    pal[1] = (unsigned short)((card & 1) ? 31 << 10 | 8 << 5 : 6 | 28 << 5);
    return 1;
}

unsigned CtrBottomSummary_IconSpecies(void) { return 0; }
int CtrBottomSummary_Icon(unsigned char *tiles, unsigned short *pal)
{ (void)tiles; (void)pal; return 0; }
int CtrBottomSummary_Pic(unsigned char *tiles, unsigned short *pal, int *flip)
{ (void)tiles; (void)pal; (void)flip; return 0; }
int CtrBottomSummary_Pic80(unsigned char *pixels, unsigned short *pal, int *flip)
{ (void)pixels; (void)pal; (void)flip; return 0; }
int CtrPokeTouch_Wallpaper(unsigned id, unsigned short *rgb555)
{ (void)id; (void)rgb555; return 0; }

static uint16_t canvas[W * H], reference[W * H];
static uint16_t at(int x, int y) { return canvas[x * H + H - 1 - y]; }

#ifndef BATTLE_UI_BEFORE
/* The battle and the Summary look the same whatever screen was up before them: HOME (its layout on) or a view of the whole lower screen. */
static void same_after_any_screen(void (*draw)(const void *), const void *v)
{
    static uint16_t kept[W * H];
    int home = sLayoutHome, full = sBallFull;

    memcpy(kept, canvas, sizeof(canvas));
    for (int i = 0; i < 4; ++i) {
        SetLayout(i & 1);
        sBallFull = i >> 1;
        draw(v);
        assert(memcmp(kept, canvas, sizeof(canvas)) == 0);
    }
    SetLayout(home);
    sBallFull = full;
}
static void draw_battle(const void *v) { CtrBattleUi_Draw(canvas, v); }
static void draw_summary(const void *v) { CtrSummaryUi_Draw(canvas, v); }
#endif

/* The state last drawn: the action menu and the Bag were redrawn for the quick ball (issue #16), so their geometry
 * is checked by the assertions on them below, not against the renderer before the restyle. */
static int sState;

static void settle(const CtrBattleView *oldRaw, const CtrBattleView *vRaw)
{
    CtrDirtyList dirty;
    static CtrBattleView oc, vc;
    const CtrBattleView *old = &oc, *v = &vc;

    oc = *oldRaw; vc = *vRaw; CtrTextCase_Battle(&oc); CtrTextCase_Battle(&vc);

    sState = v->state;

    CtrDirty_Clear(&dirty);
    CtrBattleUi_Update(canvas, old, v, &dirty);
    memcpy(reference, canvas, sizeof(canvas));
    CtrBattleUi_Draw(canvas, v);
    if (memcmp(reference, canvas, sizeof(canvas))) {
        for (int x = 0; x < W; ++x)
            for (int y = 0; y < H; ++y)
                if (reference[x * H + H - 1 - y] != canvas[x * H + H - 1 - y]) {
                    fprintf(stderr, "battle redraw mismatch at %d,%d state=%u pressed=%d cursor=%d\n", x, y, v->state,
                            v->pressed, v->cursor);
                    assert(0);
                }
    }
#ifndef BATTLE_UI_BEFORE
    same_after_any_screen(draw_battle, v);
#endif
}

/* The silhouette of a drawn state: which pixels are not the backdrop's. Restyling must not move an edge. */
static unsigned sMaskCrc;
static void mask(void)
{
    uint16_t bg = at(1, 100);

    if (sState == BUI_ACTION || sState == BUI_BAG)
        return;

    for (int x = 0; x < W; ++x)
        for (int y = 0; y < H; ++y)
            sMaskCrc = sMaskCrc * 33u + (at(x, y) != bg);
}

#ifndef BATTLE_UI_BEFORE
/* WCAG contrast of two RGB565 colours. */
static double lin(unsigned v) { double c = v / 255.0; return c <= 0.03928 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4); }
static double lum(uint16_t c)
{
    return 0.2126 * lin((c >> 11) << 3 | (c >> 13)) + 0.7152 * lin(((c >> 5) & 63) << 2 | ((c >> 5) & 63) >> 4)
         + 0.0722 * lin((c & 31) << 3 | (c & 31) >> 2);
}
static double contrast(uint16_t a, uint16_t b)
{
    double la = lum(a), lb = lum(b);

    return la > lb ? (la + 0.05) / (lb + 0.05) : (lb + 0.05) / (la + 0.05);
}

/* The flat pills of the Poke Ball style: the word of a button, and what stands on a cream (dark red) card, read on the face really drawn. */
static void flat_legibility(void)
{
    const EmPal *pal[7] = {&kEmCream, &kEmFlame, &kEmSlate, &kEmPartyBlue, &kEmPartyRed, &kEmGreen, &kEmGrey};

    if (!sStyleBall)
        return;
    sFlatPieces = 1;
    for (int i = 0; i < 7; ++i)                          /* the last one is a disabled piece: it only has to be there */
        assert(contrast(EmInkOn(pal[i]), BxFaceColour(pal[i])) >= (pal[i] == &kEmGrey ? 2.5 : 4.0));
    assert(contrast(EM_CREAM_DIM, BxFaceColour(&kEmCream)) >= 4.5 && contrast(EM_ARROW_ON, BxFaceColour(&kEmCream)) >= 4.5);
    assert(contrast(EM_CHOSEN_CURSOR, BxFaceColour(&kEmFlame)) >= 4.5);
    assert(contrast(SPpColor(5, 15), BxFaceColour(&kEmCream)) >= 3.0 && contrast(SPpColor(0, 15), BxFaceColour(&kEmCream)) >= 3.0);
    sFlatPieces = 0;
}

/* Recommendations for text on a game UI (WCAG 2.x): 4.5:1 for small text, 3:1 for large (2x and 3x labels and
 * UI components). The red surfaces and the button colours the battle screen draws white on are held to them. */
static void legibility(void)
{
    const UiSurface *red = &sUiRed;
    const UiButtonStyle *big[4] = {&red->fight, &red->bag, &red->pokemon, &red->run};
    const UiButtonStyle *small[3] = {&red->primary, &red->neutral, &red->cancel};
    const uint16_t surfaces[3] = {red->bg, red->panelLo, red->panel};

    for (int i = 0; i < 4; ++i) {
        assert(contrast(UI_TEXT, big[i]->body) >= 3.0 && contrast(UI_TEXT, big[i]->lit) >= 3.0);
    }
    for (int i = 0; i < 3; ++i)
        assert(contrast(UI_TEXT, small[i]->body) >= 4.5 && contrast(UI_TEXT, small[i]->lit) >= 4.5);
    for (int i = 0; i < 3; ++i) {
        assert(contrast(UI_TEXT, surfaces[i]) >= 4.5);
        assert(contrast(red->textDim, surfaces[i]) >= 4.5);
    }
    assert(contrast(UI_TEXT, UI_SELECT) >= 4.5 && contrast(UI_TEXT, UI_SELECT_HI) >= 4.5);
    /* The type colours behind a move's name or a badge: the ink is chosen to read on every one. */
    for (int t = 0; t < 18; ++t) {
        uint16_t c = UiTypeColor(t), ink = UiInkOn(c);

        assert(contrast(ink, c) >= 3.0);
    }
}
#endif

static void put(const char *dir, const char *name)
{
    char path[512];
    FILE *f;

    /* A modal dims the screen behind it, and a halved colour can land on the backdrop by chance: not a silhouette. */
    if (!strstr(name, "menu") && !strstr(name, "message") && !strstr(name, "yesno"))
        mask();
    if (getenv("BATTLE_UI_MASKS")) fprintf(stderr, "%s %08x\n", name, sMaskCrc);
    if (!dir)
        return;
    snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
    f = fopen(path, "wb");
    assert(f);
    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            unsigned c = at(x, y);
            fputc((int)((c >> 11) << 3), f);
            fputc((int)(((c >> 5) & 63) << 2), f);
            fputc((int)((c & 31) << 3), f);
        }
    fclose(f);
}

static unsigned sHitCrc;
static void hits(const CtrBattleView *v)
{
    if (v->state == BUI_ACTION || v->state == BUI_BAG)
        return;
    for (int y = 0; y < H; y += 3)
        for (int x = 0; x < W; x += 3) {
            int h = CtrBattleUi_Hit(v, x, y);

            sHitCrc = sHitCrc * 31u + (unsigned)(h + 7);
        }
}

static void settle_summary(const CtrSummaryUiView *oldRaw, const CtrSummaryUiView *vRaw)
{
    CtrDirtyList dirty;
    static CtrSummaryUiView oc, vc;
    const CtrSummaryUiView *old = &oc, *v = &vc;

    oc = *oldRaw; vc = *vRaw; CtrTextCase_Summary(&oc.data); CtrTextCase_Summary(&vc.data);

    CtrDirty_Clear(&dirty);
    CtrSummaryUi_Update(canvas, old, v, &dirty);
    memcpy(reference, canvas, sizeof(canvas));
    CtrSummaryUi_Draw(canvas, v);
    if (memcmp(reference, canvas, sizeof(canvas))) {
        for (int x = 0; x < W; ++x)
            for (int y = 0; y < H; ++y)
                if (reference[x * H + H - 1 - y] != canvas[x * H + H - 1 - y]) {
                    fprintf(stderr, "summary redraw mismatch at %d,%d page=%d pressed=%d\n", x, y, v->data.page, v->pressed);
                    assert(0);
                }
    }
#ifndef BATTLE_UI_BEFORE
    same_after_any_screen(draw_summary, v);
#endif
}

static void summary_hits(const CtrSummaryUiView *v)
{
    for (int y = 0; y < H; y += 3)
        for (int x = 0; x < W; x += 3)
            sHitCrc = sHitCrc * 31u + (unsigned)(CtrSummaryUi_Hit(v, x, y) + 7);
}

static void names(char *dst, size_t n, const char *s) { snprintf(dst, n, "%s", s); }
/* A name of the game's text: proper case, as the Bag's reader gives it (3ds_bottom.c CtrBottomBag_ItemName). */
static void gnames(char *dst, size_t n, const char *s) { names(dst, n, s); CtrTextCase(dst); }

/* The Party's action menu: the rows BPMenuRow draws and the D-pad rule the game's input follows (3ds_party_grid.h, recipe 0257) must
 * agree. Judged from the drawn rectangles alone: UP / DOWN go to the neighbour above or below in the same drawn column and wrap at its
 * ends, LEFT / RIGHT to the other column at the same height, or at the lowest row of the right column when it is shorter. */
static void partyMenuGrid(void)
{
    for (int n = 1; n <= 8; ++n) {
        CtrPokeTouchRect r[8];
        int xs[2], nx = 0;

        for (int i = 0; i < n; ++i) {
            r[i] = BPMenuRow(n, i);
            assert(r[i].x >= 0 && r[i].x + r[i].w <= 320 && r[i].y >= 0 && r[i].y + r[i].h <= 240 && r[i].h == 27);
            if (!nx || r[i].x != xs[nx - 1]) {
                assert(nx < 2 && (nx == 0 || r[i].x > xs[0]));
                xs[nx++] = r[i].x;
            }
            for (int j = 0; j < i; ++j)
                assert(r[i].x + r[i].w <= r[j].x || r[j].x + r[j].w <= r[i].x || r[i].y + r[i].h <= r[j].y || r[j].y + r[j].h <= r[i].y);
        }
        assert(nx == (n > 4 ? 2 : 1));
        for (int i = 0; i < n; ++i) {
            int top = 1 << 30, bottom = -1, otherTop = 1 << 30, otherBottom = -1, sameRow = -1;

            if (i > 0 && r[i].x == r[i - 1].x)
                assert(r[i].y == r[i - 1].y + 30);                       /* a column fills from the top, 30 px a row */
            if (i > 0 && r[i].x != r[i - 1].x)
                assert(r[i].y == r[0].y);                                /* the right column starts level with the left */
            for (int j = 0; j < n; ++j) {
                if (r[j].x == r[i].x) {
                    if (r[j].y < top) top = r[j].y;
                    if (r[j].y > bottom) bottom = r[j].y;
                } else {
                    if (r[j].y < otherTop) otherTop = r[j].y;
                    if (r[j].y > otherBottom) otherBottom = r[j].y;
                    if (r[j].y == r[i].y) sameRow = j;
                }
            }
            for (int d = CTR_PGRID_UP; d <= CTR_PGRID_RIGHT; ++d) {
                int to = CtrPartyGrid_Move(n, i, d);

                if (n <= 4) {
                    assert(to == -1);                                    /* one column: the game's own list input */
                    continue;
                }
                assert(to >= 0 && to < n);
                if (d == CTR_PGRID_UP) {
                    assert(r[to].x == r[i].x && r[to].y == (r[i].y > top ? r[i].y - 30 : bottom));
                } else if (d == CTR_PGRID_DOWN) {
                    assert(r[to].x == r[i].x && r[to].y == (r[i].y < bottom ? r[i].y + 30 : top));
                } else {
                    assert(r[to].x != r[i].x && r[to].y == (sameRow >= 0 ? r[i].y : otherBottom));
                    assert(sameRow < 0 || to == sameRow);
                }
            }
        }
    }
}

int main(int argc, char **argv)
{
    const char *out = getenv("BATTLE_UI_OUT"), *fontPath = getenv("BATTLE_UI_FONT");
    CtrBattleView v, old;
    int k;

    (void)argv;
    partyMenuGrid();
    if (getenv("BATTLE_UI_STYLE")) CtrPokeTouch_SetStyle(atoi(getenv("BATTLE_UI_STYLE")));   /* a viewing aid: every state in that style */
#ifndef BATTLE_UI_EXTERNAL_LOAD
#ifndef BATTLE_UI_BEFORE
    gNoPack = getenv("BATTLE_UI_NO_PACK") != NULL;
    {
        uint8_t px[24 * 24];
        uint16_t pal[16];

        /* The full-size pack icon: GBA tile order, 3x3 tiles, no sampling; absent pack: nothing, and the fallback draws. */
        if (gNoPack)
            assert(!PokeTouch_PackIcon24("berry_pouch", px, pal));
        else {
            assert(PokeTouch_PackIcon24("berry_pouch", px, pal));
            assert(px[0] == 1 && px[1] == 2);                  /* tile 0, first byte */
            assert(px[8] == 1 && px[16] == 1 && px[8 * 24] == 1);    /* tiles 1, 2 and 3 (a row of 3) */
            assert(px[4 * 24] == 0 && px[4 * 24 + 7] == 0);    /* rows 4-7 of a tile are empty in the fixture */
            assert(pal[0] == 0 && pal[1] != 0);
        }
    }
#else
    gNoPack = getenv("BATTLE_UI_NO_PACK") != NULL;
#endif
#endif
    if (fontPath) {
        FILE *f = fopen(fontPath, "rb");
        const char *smallPath = getenv("BATTLE_UI_SMALL_FONT");

        assert(f && fread(font, 1, sizeof(font), f) == sizeof(font));
        fclose(f);
        if (getenv("BATTLE_UI_WIDTHS") && (f = fopen(getenv("BATTLE_UI_WIDTHS"), "rb")) != NULL) {
            assert(fread(fontWidths, 1, sizeof(fontWidths), f) == sizeof(fontWidths));
            fclose(f);
            memset(sPtFontReady, 0, sizeof(sPtFontReady));
        }
        if (smallPath && (f = fopen(smallPath, "rb")) != NULL) {     /* the game's small font: blank unless named */
            assert(fread(smallFont, 1, sizeof(smallFont), f) == sizeof(smallFont));
            fclose(f);
            if ((smallPath = getenv("BATTLE_UI_SMALL_WIDTHS")) != NULL && (f = fopen(smallPath, "rb")) != NULL) {
                assert(fread(smallWidth, 1, sizeof(smallWidth), f) == sizeof(smallWidth));
                fclose(f);
            }
        }
    }
#ifndef BATTLE_UI_BEFORE
    legibility();
    flat_legibility();
#endif
    memset(&v, 0, sizeof(v));
    v.pressed = -1;
    v.party[0] = v.party[1] = v.party[2] = v.party[4] = 1; v.party[3] = 2;
    v.partyHp[0] = 100; v.partyHp[1] = 62; v.partyHp[2] = 35; v.partyHp[4] = 9; v.party[1] = 3; v.partyStatus[1] = 2;
    names(v.activeName, sizeof(v.activeName), "Charizard"); v.activeLevel = 52; v.activeIcon = 6; v.activeSlot = 0; v.activeHp = 158; v.activeMaxHp = 158;
    v.activeType[0] = 10; v.activeType[1] = 2; names(v.activeTypeName[0], 12, "FIRE"); names(v.activeTypeName[1], 12, "FLYING");
    { static CtrBattleView c_; c_ = v; CtrTextCase_Battle(&c_); CtrBattleUi_Draw(canvas, &c_); }   /* BUI_IDLE: the backdrop and the strip */
    put(out, "00_idle");
    old = v;

    /* ACTION */
    v.state = BUI_ACTION; v.showCursor = 1; v.cursor = BUI_ACT_FIGHT;
    settle(&old, &v); old = v; put(out, "01_action"); hits(&v);
    v.pressed = BUI_ACT_FIGHT; settle(&old, &v); old = v; put(out, "01b_action_pressed_fight"); v.pressed = -1; settle(&old, &v); old = v;
    v.activeType[1] = -1; v.activeTypeName[1][0] = 0; settle(&old, &v); old = v; put(out, "01c_action_one_type");
    v.activeType[1] = 2; names(v.activeTypeName[1], 12, "FLYING"); settle(&old, &v); old = v;
    for (k = 0; k < 4; ++k) {
        v.cursor = (int8_t)k; settle(&old, &v); old = v;
        v.pressed = (int16_t)k; settle(&old, &v); old = v;
        if (k == 3) put(out, "02_action_pressed_run");
        v.pressed = -1; settle(&old, &v); old = v;
    }
    v.showCursor = 0; settle(&old, &v); old = v;
#ifndef BATTLE_UI_BEFORE
    /* The quick ball (a wild battle): four buttons in the row, the ball's button between BAG and POKeMON with its
     * arrows in its lower corners; the cursor on it and off it, its presses, another ball, none left, the boxes full,
     * one kind only (no arrows), and back to three buttons (a trainer). */
    v.ball = CTR_QUICK_BALL_READY; v.ballCount = 4; v.ballPlace = 1; v.ballItem = 2; v.ballQty = 21;
    gnames(v.ballName, BUI_ITEM_LEN, "GREAT BALL");
    settle(&old, &v); old = v; put(out, "02b_action_ball");
    assert(CtrBattleUi_Hit(&v, 8 + 30, 120 + 30) == BUI_ACT_BAG);
    assert(CtrBattleUi_Hit(&v, 85 + 36, 120 + 30) == BUI_ACT_BALL);
    assert(CtrBattleUi_Hit(&v, 85 + 13, 120 + 95) == BUI_ACT_BALL_PREV);
    assert(CtrBattleUi_Hit(&v, 85 + 73 - 13, 120 + 95) == BUI_ACT_BALL_NEXT);
    assert(CtrBattleUi_Hit(&v, 162 + 36, 120 + 30) == BUI_ACT_POKEMON);
    assert(CtrBattleUi_Hit(&v, 239 + 36, 120 + 30) == BUI_ACT_RUN);
    assert(CtrBattleUi_Hit(&v, 150, 60) == BUI_ACT_FIGHT);
    v.showCursor = 1;
    for (k = 0; k < 5; ++k) {
        v.cursor = (int8_t)k; settle(&old, &v); old = v;
    }
    v.cursor = CTR_ACTION_BALL;
    for (k = BUI_ACT_BALL; k <= BUI_ACT_BALL_NEXT; ++k) {
        v.pressed = (int16_t)k; settle(&old, &v); old = v;
        if (k == BUI_ACT_BALL) put(out, "02c_action_ball_pressed");
        v.pressed = -1; settle(&old, &v); old = v;
    }
    v.pressed = 2; settle(&old, &v); old = v; v.pressed = -1; settle(&old, &v); old = v;
    v.ballPlace = 2; v.ballItem = 3; v.ballQty = 8; gnames(v.ballName, BUI_ITEM_LEN, "ULTRA BALL");
    settle(&old, &v); old = v;
    v.ball = CTR_QUICK_BALL_EMPTY; v.ballCount = 0; settle(&old, &v); old = v; put(out, "02d_action_no_balls");
    assert(CtrBattleUi_Hit(&v, 85 + 13, 120 + 95) == BUI_ACT_BALL);    /* no arrows: the button only says so */
    v.ball = CTR_QUICK_BALL_FULL; v.ballCount = 4; settle(&old, &v); old = v;
    v.ball = CTR_QUICK_BALL_AREA; v.ballCount = 4; settle(&old, &v); old = v;     /* NUZLOCKE: this area's catch was used: grey, with its words */
    assert(CtrBattleUi_Hit(&v, 85 + 13, 120 + 95) == BUI_ACT_BALL);    /* no arrows either */
    v.ball = CTR_QUICK_BALL_READY; v.ballCount = 1; settle(&old, &v); old = v;
    assert(CtrBattleUi_Hit(&v, 85 + 13, 120 + 95) == BUI_ACT_BALL);    /* one kind of ball: no other to go to */
    v.ball = CTR_QUICK_BALL_NONE; v.cursor = 0; settle(&old, &v); old = v;
    assert(CtrBattleUi_Hit(&v, 8 + 30, 120 + 30) == BUI_ACT_BAG && CtrBattleUi_Hit(&v, 111 + 30, 120 + 30) == BUI_ACT_POKEMON
           && CtrBattleUi_Hit(&v, 214 + 30, 120 + 30) == BUI_ACT_RUN);
    /* RUN when fleeing is impossible (a trainer, a trap): grey, with its words, and a tap on it is nothing; the rest still answers. */
    v.runBlocked = 1; settle(&old, &v); old = v; put(out, "02e_action_run_blocked");
    assert(CtrBattleUi_Hit(&v, 214 + 30, 120 + 30) == -1);
    assert(CtrBattleUi_Hit(&v, 111 + 30, 120 + 30) == BUI_ACT_POKEMON && CtrBattleUi_Hit(&v, 8 + 30, 120 + 30) == BUI_ACT_BAG);
    v.ball = CTR_QUICK_BALL_READY; v.ballCount = 2; v.ballQty = 7; v.ballItem = 1; names(v.ballName, BUI_ITEM_LEN, "POKE BALL");
    settle(&old, &v); old = v; put(out, "02f_action_ball_run_blocked");       /* the ball's xN beside the grey RUN */
    assert(CtrBattleUi_Hit(&v, 239 + 36, 120 + 30) == -1 && CtrBattleUi_Hit(&v, 85 + 36, 120 + 30) == BUI_ACT_BALL);
    v.runBlocked = 0; v.ball = CTR_QUICK_BALL_NONE; settle(&old, &v); old = v;
    assert(CtrBattleUi_Hit(&v, 214 + 30, 120 + 30) == BUI_ACT_RUN);
    v.showCursor = 0; settle(&old, &v); old = v;
#endif

    /* MOVE */
    v.state = BUI_MOVE; v.showCursor = 1; v.cursor = 1;
    for (k = 0; k < 4; ++k) {
        CtrBattleMove *m = &v.move[k];
        static const char *const nm[4] = {"FLAMETHROWER", "EARTHQUAKE", "SURF", "THUNDERBOLT"};
        static const char *const tn[4] = {"FIRE", "GROUND", "WATER", "ELECTR"};
        static const int ty[4] = {10, 4, 11, 13};

        m->present = k != 3 || 1; m->type = (uint8_t)ty[k];
        names(m->name, sizeof(m->name), nm[k]); names(m->typeName, sizeof(m->typeName), tn[k]);
        names(m->power, sizeof(m->power), k == 2 ? "-" : "90");
        m->maxPp = 15; m->pp = (uint8_t)(k == 0 ? 15 : k == 1 ? 7 : k == 2 ? 3 : 0);
    }
    v.move[3].present = 0;
    settle(&old, &v); old = v; put(out, "03_moves"); hits(&v);
#ifndef BATTLE_UI_BEFORE
    if (sStyleBall) {
        /* Poke Ball: cards of 152 x 66 at x 6 and 162, y 32 and 101; the button of the ball is the way back. */
        assert(CtrBattleUi_Hit(&v, 80, 60) == 0 && CtrBattleUi_Hit(&v, 240, 60) == 1 && CtrBattleUi_Hit(&v, 80, 130) == 2);
        assert(CtrBattleUi_Hit(&v, 240, 130) == -1 && CtrBattleUi_Hit(&v, 160, 60) == -1 && CtrBattleUi_Hit(&v, 100, 200) == -1);
        assert(CtrBattleUi_Hit(&v, 286, 192) == BUI_CANCEL && CtrBattleUi_Hit(&v, 286, 230) == -1);
    } else {
    /* Llama: the move cards are 150 x 53 at x 8 and 162, y 36 and 93; CANCEL is the tall slate button right of the text window (an empty slot answers nothing). */
    assert(CtrBattleUi_Hit(&v, 8 + 75, 36 + 25) == 0 && CtrBattleUi_Hit(&v, 162 + 75, 36 + 25) == 1 && CtrBattleUi_Hit(&v, 8 + 75, 93 + 25) == 2);
    assert(CtrBattleUi_Hit(&v, 162 + 75, 93 + 25) == -1 && CtrBattleUi_Hit(&v, 159, 60) == -1 && CtrBattleUi_Hit(&v, 100, 200) == -1);
    assert(CtrBattleUi_Hit(&v, 240 + 36, 154 + 40) == BUI_CANCEL && CtrBattleUi_Hit(&v, 240 + 36, 154 + 77) == BUI_CANCEL && CtrBattleUi_Hit(&v, 240 + 36, 153) == -1);
    }
#endif
#ifndef BATTLE_UI_BEFORE
    if (getenv("BATTLE_UI_MATCHUPS")) {
        /* The matchup badges (opt-in: the baseline comparison above does not draw them). On the last row of each move
         * card, at its left under POW, a badge in the colour of its meaning (x2 and x4 green, x1/2 orange, x0 grey): that colour
         * is counted over the row, and the other three must not appear in it. (Llama: the badge moved from the second row, right of POW,
         * to the third, under it, as the mockup draws it.) */
        static const uint8_t fx[4] = {CTR_FX_DOUBLE, CTR_FX_HALF, CTR_FX_IMMUNE, CTR_FX_QUADRUPLE};
        const uint16_t fill[4] = {kBFxColor[CTR_FX_DOUBLE], kBFxColor[CTR_FX_HALF], kBFxColor[CTR_FX_IMMUNE], kBFxColor[CTR_FX_QUADRUPLE]};
        CtrBattleView w = v;

        for (k = 0; k < 4; ++k) {
            w.move[k] = v.move[k < 3 ? k : 0];
            w.move[k].present = 1;
            w.move[k].matchup = fx[k];
        }
        w.showCursor = 0;
        settle(&old, &w); old = w; put(out, "03b_move_matchups");
        for (k = 0; k < 4; ++k) {
            const CtrPokeTouchRect card = sStyleBall ? BrCard(k) : sBCard[k], *r = &card;
            const int y0 = sStyleBall ? 26 : 34, x0 = sStyleBall ? 62 : 13, x1 = sStyleBall ? 144 : 86;
            int found = 0;

            for (int y = r->y + y0; y < r->y + y0 + 13; ++y)
                for (int x = r->x + x0; x < r->x + x1; ++x)
                    found += at(x, y) == fill[k];
            assert(found >= 12);           /* the mark is there, in the colour of its meaning */
            for (int c = 0; c < 4; ++c)
                if (c != k) {
                    int other = 0;

                    for (int y = r->y + y0; y < r->y + y0 + 13; ++y)
                        for (int x = r->x + x0; x < r->x + x1; ++x)
                            other += at(x, y) == fill[c];
                    assert(other == 0);    /* and in no other */
                }
        }
        /* A neutral hit draws nothing: the row of the first card has none of its colour any more. */
        {
            const CtrPokeTouchRect card = sStyleBall ? BrCard(0) : sBCard[0], *r = &card;
            const int y0 = sStyleBall ? 26 : 34, x0 = sStyleBall ? 62 : 13, x1 = sStyleBall ? 144 : 86;
            int left = 0;

            w.move[0].matchup = CTR_FX_NONE;
            settle(&old, &w); old = w;
            for (int y = r->y + y0; y < r->y + y0 + 13; ++y)
                for (int x = r->x + x0; x < r->x + x1; ++x)
                    left += at(x, y) == fill[0];
            assert(left == 0);
        }
        settle(&old, &v); old = v;       /* and back to the cards without tags */
    }
#endif
#ifndef BATTLE_UI_BEFORE
    if (getenv("BATTLE_UI_TYPES")) {
        /* The type sheet's eighteen cards (opt-in), four to a screen: "98_types_N", for a comparison with the sheet. */
        static const struct { const char *name, *type; int t, pp, max, fx; } kSheet[18] = {
            {"FLAMETHROWER", "FIRE", 10, 10, 15, CTR_FX_DOUBLE}, {"EARTHQUAKE", "GROUND", 4, 8, 10, CTR_FX_HALF},
            {"SURF", "WATER", 11, 3, 15, CTR_FX_IMMUNE}, {"SOLARBEAM", "GRASS", 12, 4, 10, CTR_FX_QUADRUPLE},
            {"THUNDERBOLT", "ELECTR", 13, 15, 15, CTR_FX_DOUBLE}, {"ICE BEAM", "ICE", 15, 10, 10, CTR_FX_DOUBLE},
            {"AERIAL ACE", "FLYING", 2, 20, 20, CTR_FX_DOUBLE}, {"ROCK SLIDE", "ROCK", 5, 10, 10, CTR_FX_DOUBLE},
            {"CROSS CHOP", "FIGHT", 1, 5, 5, CTR_FX_DOUBLE}, {"SLUDGE BOMB", "POISON", 3, 10, 10, CTR_FX_DOUBLE},
            {"MEGAHORN", "BUG", 6, 7, 10, CTR_FX_DOUBLE}, {"IRON TAIL", "STEEL", 8, 12, 15, CTR_FX_HALF},
            {"PSYCHIC", "PSYCHC", 14, 10, 10, CTR_FX_DOUBLE}, {"SHADOW BALL", "GHOST", 7, 12, 15, CTR_FX_DOUBLE},
            {"CRUNCH", "DARK", 17, 15, 15, CTR_FX_DOUBLE}, {"DRAGON CLAW", "DRAGON", 16, 15, 15, CTR_FX_DOUBLE},
            {"BODY SLAM", "NORMAL", 0, 15, 15, CTR_FX_NEUTRAL}, {"CURSE", "???", 9, 10, 10, CTR_FX_NEUTRAL}};
        CtrBattleView w = v;

        w.showCursor = 0; w.pressed = -1;
        for (int screen = 0; screen < 5; ++screen) {
            char name[32];

            for (k = 0; k < 4; ++k) {
                CtrBattleMove *m = &w.move[k];
                int n = screen * 4 + k;

                memset(m, 0, sizeof(*m));
                if (n >= 18)
                    continue;
                m->present = 1; m->type = (uint8_t)kSheet[n].t; m->pp = (uint8_t)kSheet[n].pp; m->maxPp = (uint8_t)kSheet[n].max;
                m->matchup = (uint8_t)kSheet[n].fx;
                names(m->name, sizeof(m->name), kSheet[n].name); names(m->typeName, sizeof(m->typeName), kSheet[n].type);
            }
            settle(&old, &w); old = w;
            snprintf(name, sizeof(name), "98_types_%d", screen);
            put(out, name);
        }
        settle(&old, &v); old = v;
    }
#endif
#ifndef BATTLE_UI_BEFORE
    if (getenv("BATTLE_UI_MOCK")) {
        /* The reference mockup's data (opt-in): drawn as "99_mock" for a pixel comparison with the design (llama2_mockup.html, panel 2:
         * the moves; the tray of panel 1: five balls, the fourth fainted, one empty slot). */
        static const char *const nm[4] = {"EARTHQUAKE", "FLAMETHROWER", "DRAGON CLAW", "SWORDS DANCE"};
        static const char *const tn[4] = {"GROUND", "FIRE", "DRAGON", "NORMAL"};
        static const int ty[4] = {4, 10, 16, 0}, pp[4] = {10, 15, 2, 20}, mp[4] = {10, 15, 15, 20};
        static const uint8_t fx[4] = {CTR_FX_DOUBLE, CTR_FX_HALF, CTR_FX_NONE, CTR_FX_NONE};
        static const char *const pw[4] = {"100", "90", "80", "-"};
        CtrBattleView w = v;

        for (k = 0; k < 4; ++k) {
            CtrBattleMove *m = &w.move[k];

            memset(m, 0, sizeof(*m));
            m->present = 1; m->type = (uint8_t)ty[k]; m->pp = (uint8_t)pp[k]; m->maxPp = (uint8_t)mp[k]; m->matchup = fx[k];
            names(m->name, sizeof(m->name), nm[k]); names(m->typeName, sizeof(m->typeName), tn[k]);
            names(m->power, sizeof(m->power), pw[k]);
            names(m->accuracy, sizeof(m->accuracy), k == 3 ? "-" : "100");
        }
        w.move[0].stab = 1;
        names(w.move[0].desc, sizeof(w.move[0].desc), "A quake that hits everyone in the battle.");
        w.cursor = 0; w.showCursor = 1; w.pressed = -1;
        for (k = 0; k < 6; ++k) { w.party[k] = 1; w.partyHp[k] = 100; w.partyStatus[k] = 0; }
        w.party[5] = 0; w.partyHp[1] = 82; w.partyHp[2] = 44; w.party[3] = 2; w.partyHp[3] = 0; w.activeSlot = 0;
        settle(&old, &w); old = w; put(out, "99_mock");
        w.showCursor = 0; w.pressed = 1; settle(&old, &w); old = w; put(out, "99_mock_card");
        w.pressed = BUI_CANCEL; settle(&old, &w); old = w; put(out, "99_mock_cancel");
        w.pressed = -1; w.showCursor = 1; w.cursor = 1; settle(&old, &w); old = w; put(out, "99_mock_second");
        {
            /* panel 4 of the mockup: the Party's six cards, the first chosen, one with a status, one fainted, one slot empty */
            static const char *const pn[5] = {"GROUDON", "CHARIZARD", "PIKACHU", "ONIX", "GYARADOS"};
            static const uint8_t lv[5] = {100, 36, 30, 25, 28};
            static const uint16_t hp[5] = {319, 98, 31, 0, 90}, mx[5] = {319, 120, 70, 80, 90};
            CtrBattleView q = w;

            q.state = BUI_PARTY; q.cursor = 0; q.showCursor = 1;
            memset(&q.pty, 0, sizeof(q.pty));
            for (k = 0; k < 5; ++k) {
                q.pty.present[k] = 1; q.pty.level[k] = lv[k]; q.pty.hp[k] = hp[k]; q.pty.maxHp[k] = mx[k]; q.pty.icon[k] = (uint16_t)(k + 1);
                names(q.pty.name[k], sizeof(q.pty.name[k]), pn[k]);
            }
            q.pty.status[2] = 2; q.pty.cursor = 0; q.pty.mode = BUI_PTY_SWITCH;
            settle(&old, &q); old = q; put(out, "99_mock_party");
            q.pty.cursor = 3; settle(&old, &q); old = q; put(out, "99_mock_party_fainted_chosen");
            settle(&old, &w); old = w;
        }
        settle(&old, &v); old = v;
    }
#endif
    v.pressed = 2; settle(&old, &v); old = v; v.pressed = -1; settle(&old, &v); old = v;
    v.pressed = BUI_CANCEL; settle(&old, &v); old = v; put(out, "04_moves_cancel_pressed");
    v.pressed = -1; v.cursor = 0; settle(&old, &v); old = v;

    /* TARGET */
    v.state = BUI_TARGET;
    for (k = 0; k < 4; ++k) {
        CtrBattleTarget *t = &v.target[k];
        static const char *const nm[4] = {"RATICATE", "PIDGEOT", "CHARIZARD", "BLASTOISE"};

        t->present = 1; t->side = (uint8_t)(k >= 2); t->battler = (int8_t)k; t->level = (uint8_t)(30 + 7 * k);
        t->maxHp = 120; t->hp = (uint16_t)(120 - 35 * k);
        names(t->name, sizeof(t->name), nm[k]);
    }
    v.target[1].present = 0;
    settle(&old, &v); old = v; put(out, "05_targets"); hits(&v);
#ifndef BATTLE_UI_BEFORE
    if (sStyleBall) {
        assert(CtrBattleUi_Hit(&v, 80, 60) == 0 && CtrBattleUi_Hit(&v, 240, 60) == -1);
        assert(CtrBattleUi_Hit(&v, 80, 130) == 2 && CtrBattleUi_Hit(&v, 240, 130) == 3 && CtrBattleUi_Hit(&v, 286, 192) == BUI_CANCEL);
    } else {
    assert(CtrBattleUi_Hit(&v, 8 + 75, 36 + 25) == 0 && CtrBattleUi_Hit(&v, 162 + 75, 36 + 25) == -1);
    assert(CtrBattleUi_Hit(&v, 8 + 75, 93 + 25) == 2 && CtrBattleUi_Hit(&v, 162 + 75, 93 + 25) == 3 && CtrBattleUi_Hit(&v, 240 + 36, 154 + 40) == BUI_CANCEL);
    }
#endif
    v.pressed = 0; settle(&old, &v); old = v; v.pressed = -1; settle(&old, &v); old = v;

    /* SAFARI */
    v.state = BUI_SAFARI; v.cursor = 2;
    settle(&old, &v); old = v; put(out, "06_safari"); hits(&v);
    v.pressed = 1; settle(&old, &v); old = v; v.pressed = -1; settle(&old, &v); old = v;

    /* BAG */
    v.state = BUI_BAG;
    {
        CtrBattleBag *b = &v.bag;
        static const char *const nm[5] = {"POTION", "SUPER POTION", "ANTIDOTE", "REVIVE", "FULL HEAL"};

        b->pocket = 0; b->count = 9; b->cursor = 1; b->first = 0;
        for (k = 0; k < 5; ++k) { b->row[k].item = (uint16_t)(k + 1); b->row[k].qty = (uint16_t)(20 - 3 * k); gnames(b->row[k].name, BUI_ITEM_LEN, nm[k]); }
        b->selItem = 2; gnames(b->selName, BUI_ITEM_LEN, "SUPER POTION");
        names(b->selDesc, BUI_DESC_LEN, "Restores the HP of one POKeMON by 50 points.");
    }
    settle(&old, &v); old = v; put(out, "07_bag"); hits(&v);
    /* The scroll rail is a slider: the arrows are their own buttons, the rail between them takes a press anywhere on it, and its target
     * runs from the first item at the top to the last at the bottom, never going back. */
    if (sStyleBall) {
        assert(CtrBattleUi_Hit(&v, 310, 20) == BUI_BAG_RAIL && CtrBattleUi_Hit(&v, 310, 150) == BUI_BAG_RAIL && CtrBattleUi_Hit(&v, 286, 192) == BUI_BAG_CANCEL);
        assert(CtrBattleUi_Hit(&v, 200, 15) == BUI_BAG_ROW && CtrBattleUi_Hit(&v, 200, 150) == BUI_BAG_ROW + 4 && CtrBattleUi_Hit(&v, 220, 195) == BUI_BAG_ROW + 1);   /* USE: the chosen row */
    } else {
    assert(CtrBattleUi_Hit(&v, 180, 165) == BUI_BAG_DOWN);
    assert(CtrBattleUi_Hit(&v, 180, 40) == -1);                       /* the up arrow with nothing above */
    assert(CtrBattleUi_Hit(&v, 180, 80) == BUI_BAG_RAIL && CtrBattleUi_Hit(&v, 180, 140) == BUI_BAG_RAIL);
    }
    {
        int last = -1;

        for (int y = 50; y <= 160; ++y) {
            int t = CtrBattleUi_BagRailTarget(&v.bag, y);

            assert(t >= last && t >= 0 && t <= v.bag.count - 1);
            last = t;
        }
        assert(CtrBattleUi_BagRailTarget(&v.bag, sStyleBall ? 10 : 40) == 0 && CtrBattleUi_BagRailTarget(&v.bag, 170) == v.bag.count - 1);
    }
    v.pressed = BUI_BAG_ROW + 2; settle(&old, &v); old = v; v.pressed = -1; settle(&old, &v); old = v;
    /* The Berry Pouch in the Bag: BERRIES beside the title, which takes the whole width without it. */
    v.bag.berries = 365; settle(&old, &v); old = v;
    assert(CtrBattleUi_Hit(&v, sStyleBall ? 60 : 260, 16) == BUI_BAG_BERRIES);
    v.pressed = BUI_BAG_BERRIES; settle(&old, &v); old = v; put(out, "08_bag_berries_pressed"); v.pressed = -1; settle(&old, &v); old = v;
    v.bag.berries = 0; settle(&old, &v); old = v;
    assert(CtrBattleUi_Hit(&v, sStyleBall ? 60 : 260, 16) == -1);
    v.bag.menuCount = 2; v.bag.menuCursor = 0; names(v.bag.menuName[0], 12, "USE"); names(v.bag.menuName[1], 12, "CANCEL");
    settle(&old, &v); old = v; put(out, "09_bag_menu"); hits(&v);
    v.bag.menuCount = 0; names(v.bag.message, sizeof(v.bag.message), "The POKeMON's HP was restored by 50 points.");
    settle(&old, &v); old = v; put(out, "10_bag_message"); v.bag.message[0] = 0; settle(&old, &v); old = v;

    /* PARTY */
    v.state = BUI_PARTY;
    {
        CtrBattleParty *p = &v.pty;
        static const char *const nm[6] = {"CHARIZARD", "PIDGEOT", "SNORLAX", "ALAKAZAM", "GENGAR", "BLASTOISE"};

        for (k = 0; k < 6; ++k) {
            p->present[k] = 1; p->level[k] = (uint8_t)(50 + k); p->maxHp[k] = 150; p->hp[k] = (uint16_t)(150 - 30 * k);
            p->icon[k] = (uint16_t)(k + 1); names(p->name[k], sizeof(p->name[k]), nm[k]);
        }
        p->status[1] = 2; p->status[4] = 5; p->hp[3] = 0; p->cursor = 2; p->mode = BUI_PTY_SWITCH;
    }
    settle(&old, &v); old = v; put(out, "11_party"); hits(&v);
#ifndef BATTLE_UI_BEFORE
    {   /* A shiny one's star: after the name, or on the icon's corner when the name leaves no room; only on its own card. */
        enum { GOLD = UI_RGB(255, 213, 82) };
        static uint8_t plain[W * H];
        CtrBattleView shiny = v;
        int after = 0, corner = 0, elsewhere = 0;

        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                plain[y * W + x] = TsGet(x, y) == GOLD;
        shiny.pty.shiny[1] = shiny.pty.shiny[2] = 1;
        names(shiny.pty.name[2], sizeof(shiny.pty.name[2]), "WWWWWWWWWW"); shiny.pty.level[2] = 100;
        settle(&old, &shiny); put(out, "11_party_shiny");
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                if (TsGet(x, y) == GOLD && !plain[y * W + x]) {
                    if (y < 59 && x >= 162 + 52) ++after;
                    else if (y >= 59 && y < 112 && x < 8 + 48 + (sStyleBall ? 4 : 0)) ++corner;
                    else ++elsewhere;
                }
        assert(after == 23 && corner == 23 && elsewhere == 0);
        settle(&shiny, &v);
    }
#endif
#ifndef BATTLE_UI_BEFORE
    if (sStyleBall) {
        /* Poke Ball: cards of 152 x 52 at x 6 and 162, y 5, 60 and 115. */
        assert(CtrBattleUi_Hit(&v, 80, 30) == BUI_PTY_SLOT && CtrBattleUi_Hit(&v, 240, 30) == BUI_PTY_SLOT + 1);
        assert(CtrBattleUi_Hit(&v, 240, 85) == BUI_PTY_SLOT + 3 && CtrBattleUi_Hit(&v, 80, 140) == BUI_PTY_SLOT + 4);
        assert(CtrBattleUi_Hit(&v, 80, 58) == -1 && CtrBattleUi_Hit(&v, 160, 30) == -1 && CtrBattleUi_Hit(&v, 100, 200) == -1);
        assert(CtrBattleUi_Hit(&v, 286, 192) == BUI_PTY_CANCEL && CtrBattleUi_Hit(&v, 286, 230) == -1);
    } else {
    /* Llama: the six cards are 150 x 51 at x 8 and 162, y 6, 59 and 112, two px apart down the columns; the text window answers nothing. */
    assert(CtrBattleUi_Hit(&v, 8 + 75, 6 + 25) == BUI_PTY_SLOT && CtrBattleUi_Hit(&v, 162 + 75, 6 + 25) == BUI_PTY_SLOT + 1);
    assert(CtrBattleUi_Hit(&v, 162 + 75, 59 + 25) == BUI_PTY_SLOT + 3 && CtrBattleUi_Hit(&v, 8 + 75, 112 + 25) == BUI_PTY_SLOT + 4);
    assert(CtrBattleUi_Hit(&v, 8 + 75, 57 + 1) == -1 && CtrBattleUi_Hit(&v, 160, 30) == -1 && CtrBattleUi_Hit(&v, 100, 200) == -1);
    assert(CtrBattleUi_Hit(&v, 240 + 36, 170 + 30) == BUI_PTY_CANCEL && CtrBattleUi_Hit(&v, 240 + 36, 169) == -1);
    }
#endif
    v.pressed = BUI_PTY_SLOT + 1; settle(&old, &v); old = v; v.pressed = -1; settle(&old, &v); old = v;
    v.pressed = BUI_PTY_CANCEL; settle(&old, &v); old = v; put(out, "12_party_cancel_pressed"); v.pressed = -1; settle(&old, &v); old = v;
    v.pty.panel = BUI_PTY_ACTIONS; v.pty.menuCount = 3; v.pty.menuCursor = 0;
    names(v.pty.menuName[0], 14, "SHIFT"); names(v.pty.menuName[1], 14, "SUMMARY"); names(v.pty.menuName[2], 14, "CANCEL");
    settle(&old, &v); old = v; put(out, "13_party_menu"); hits(&v);
    v.pty.panel = BUI_PTY_YESNO; v.pty.menuCount = 2; names(v.pty.menuName[0], 14, "YES"); names(v.pty.menuName[1], 14, "NO");
    settle(&old, &v); old = v;
    v.pty.panel = BUI_PTY_TEXT; names(v.pty.message, sizeof(v.pty.message), "CHARIZARD is already in battle!");
    settle(&old, &v); old = v; put(out, "14_party_message"); hits(&v);
    v.pty.panel = BUI_PTY_NONE; v.pty.tag[0] = BUI_PTY_TAG_ABLE; v.pty.tag[1] = BUI_PTY_TAG_NOT_ABLE; v.pty.tag[2] = BUI_PTY_TAG_LEARNED;
    v.pty.tag[3] = BUI_PTY_TAG_NO_USE; v.pty.tag[4] = BUI_PTY_TAG_ABLE; settle(&old, &v); old = v; put(out, "12b_party_teach");
    memset(v.pty.tag, 0, sizeof(v.pty.tag)); settle(&old, &v); old = v;
    v.pty.mode = BUI_PTY_FORCED; settle(&old, &v); old = v; put(out, "15_party_forced"); hits(&v);
#ifndef BATTLE_UI_BEFORE
    /* A Rare Candy's level up: the card over the slots with the new stats, OK in CANCEL's place; pressed and not. */
    v.pty.mode = BUI_PTY_SWITCH; v.pty.panel = BUI_PTY_LEVELUP; v.pty.lvSlot = 0; v.pty.lvLevel = 51;
    for (k = 0; k < 6; ++k) { v.pty.lvStat[k] = (uint16_t)(120 + 9 * k); v.pty.lvGain[k] = (int16_t)(1 + k % 3); }
    names(v.pty.message, sizeof(v.pty.message), "CHARIZARD grew to Lv. 51!");
    settle(&old, &v); old = v; put(out, "15b_party_levelup");
    v.pressed = BUI_PTY_MESSAGE; settle(&old, &v); old = v; v.pressed = -1; settle(&old, &v); old = v;
    v.pty.panel = BUI_PTY_NONE; v.pty.mode = BUI_PTY_FORCED; settle(&old, &v); old = v;
    /* Picking several (a link battle): CONFIRM over CANCEL, the order on the picked cards; the cursor on each button in turn. */
    v.pty.mode = BUI_PTY_MULTI; v.pty.button = 0; v.pty.entryLimit = 3; v.pty.entryCount = 2;
    for (k = 0; k < 6; ++k) v.pty.entry[k] = BUI_PTY_ABLE;
    v.pty.entry[1] = BUI_PTY_FIRST; v.pty.entry[2] = BUI_PTY_FIRST + 1; v.pty.entry[3] = BUI_PTY_NOT_ABLE;
    settle(&old, &v); old = v; put(out, "15c_party_multi");
    v.pty.button = 1; settle(&old, &v); old = v;
    v.pressed = BUI_PTY_CONFIRM; settle(&old, &v); old = v; v.pressed = BUI_PTY_CANCEL; settle(&old, &v); old = v; v.pressed = -1; settle(&old, &v); old = v;
    assert(CtrBattleUi_Hit(&v, sStyleBall ? 210 : 270, sStyleBall ? 195 : 185) == BUI_PTY_CONFIRM && CtrBattleUi_Hit(&v, 280, sStyleBall ? 195 : 220) == BUI_PTY_CANCEL);
    /* A multi battle's two teams before it starts: six cards, nothing to touch, the note over the place of the buttons. */
    v.pty.mode = BUI_PTY_SHOWCASE; v.pty.button = -1; v.pty.cursor = -1; memset(v.pty.entry, 0, sizeof(v.pty.entry));
    for (k = 0; k < 6; ++k) { v.pty.present[k] = 1; v.pty.level[k] = (uint8_t)(50 + k); v.pty.maxHp[k] = 100; v.pty.hp[k] = (uint16_t)(100 - 17 * k); }
    v.pty.hp[5] = 0;
    names(v.pty.caption, sizeof(v.pty.caption), "Your team and Rick's.");
    settle(&old, &v); old = v; put(out, "15d_party_showcase");
    assert(CtrBattleUi_Hit(&v, 8 + 75, 6 + 25) == -1 && CtrBattleUi_Hit(&v, 162 + 75, 59 + 25) == -1);
    assert(CtrBattleUi_Hit(&v, 270, 185) == -1 && CtrBattleUi_Hit(&v, 270, 220) == -1 && CtrBattleUi_Hit(&v, 100, 200) == -1);
    v.pressed = BUI_PTY_SLOT; settle(&old, &v); old = v; v.pressed = -1; settle(&old, &v); old = v;
    v.pty.mode = BUI_PTY_FORCED; v.pty.button = -1; v.pty.entryLimit = v.pty.entryCount = 0; settle(&old, &v); old = v;
#endif
    v.state = BUI_ACTION; settle(&old, &v); old = v;
    v.state = BUI_IDLE; settle(&old, &v);

    /* SUMMARY */
    {
        CtrSummaryUiView sv, so;
        int tab;

        memset(&sv, 0, sizeof(sv));
        sv.pressed = -1;
        sv.icon = 1;
        sv.data.ready = 1; sv.data.mon = 0; sv.data.cursor = 0; sv.data.level[0] = 0;
        names(sv.data.nickname, 12, "CHARIZARD"); names(sv.data.species, 12, "CHARIZARD"); names(sv.data.level, 8, "50");
        names(sv.data.gender, 2, "M"); names(sv.data.dex, 8, "006"); names(sv.data.ot, 16, "RED"); names(sv.data.id, 8, "12345");
        names(sv.data.item, 20, "LEFTOVERS"); names(sv.data.types[0], 12, "FIRE"); names(sv.data.types[1], 12, "FLYING");
        sv.data.typeIds[0] = 10; sv.data.typeIds[1] = 2;
        names(sv.data.hp, 12, "120/150"); sv.data.hpCur = 120; sv.data.hpMax = 150;
        for (k = 0; k < 5; ++k) names(sv.data.stats[k], 8, k == 0 ? "104" : "89");
        names(sv.data.exp, 12, "125000"); names(sv.data.nextExp, 12, "4200");
        names(sv.data.ability, 16, "BLAZE"); names(sv.data.abilityDesc, 64, "Powers up FIRE moves in a pinch.");
        names(sv.data.memo, 256, "Hatched at Pallet Town. Met at Lv5.");
        names(sv.data.nature, 12, "ADAMANT"); sv.data.natureId = 3; sv.data.ribbons = 2;
        for (k = 0; k < 4; ++k) {
            static const char *const mv[4] = {"FLAMETHROWER", "WING ATTACK", "DRAGON CLAW", "SLASH"};
            static const char *const mt[4] = {"FIRE", "FLYING", "DRAGON", "NORMAL"};
            static const unsigned char mi[4] = {10, 2, 16, 0};

            sv.data.moves[k] = (unsigned short)(k + 1);
            names(sv.data.moveNames[k], 16, mv[k]); names(sv.data.pp[k], 12, "15/15"); names(sv.data.moveTypes[k], 12, mt[k]);
            names(sv.data.power[k], 8, "90"); names(sv.data.accuracy[k], 8, "100"); sv.data.moveTypeIds[k] = mi[k];
        }
        names(sv.data.moveDesc, 256, "A powerful fire attack that may burn the target.");
        so = sv;
        { CtrSummaryUiView c_ = so; CtrTextCase_Summary(&c_.data); CtrSummaryUi_Draw(canvas, &c_); }   /* the screen opens drawn in full; updates follow */
        for (tab = 0; tab < 5; ++tab) {
            static const char *const nm[5] = {"16_summary_info", "17_summary_stats", "18_summary_moves", "19_summary_move_details",
                                              "20_summary_trainer"};

            sv.data.page = tab == 1 ? SUI_PAGE_SKILLS : tab == 2 ? SUI_PAGE_MOVES : tab == 3 ? SUI_PAGE_MOVES_INFO : SUI_PAGE_INFO;
            sv.trainer = tab == 4;
            sv.data.cursor = tab == 3 ? 1 : 0;
            settle_summary(&so, &sv); so = sv; put(out, nm[tab]); summary_hits(&sv);
            sv.pressed = SUI_HIT_NEXT; settle_summary(&so, &sv); so = sv;
            sv.pressed = SUI_HIT_BACK; settle_summary(&so, &sv); so = sv;
            sv.pressed = SUI_HIT_TAB + 1; settle_summary(&so, &sv); so = sv;
            sv.pressed = -1; settle_summary(&so, &sv); so = sv;
        }
        /* STATS' other view: the IVs as bars, the EVs, Hidden Power; the switch in its corner is hit on STATS only. */
        {
            static const unsigned char iv[6] = {25, 30, 14, 31, 19, 28}, ev[6] = {6, 0, 0, 252, 0, 252};

            sv.data.page = SUI_PAGE_SKILLS; sv.trainer = 0; sv.pressed = -1; sv.ivView = 1;
            memcpy(sv.data.iv, iv, sizeof(iv)); memcpy(sv.data.ev, ev, sizeof(ev));
            sv.data.hpType = 10; sv.data.hpPower = 70; names(sv.data.hpTypeName, sizeof(sv.data.hpTypeName), "FIRE");
            settle_summary(&so, &sv); so = sv; put(out, "21_summary_iv_ev"); summary_hits(&sv);
            assert(CtrSummaryUi_Hit(&sv, sStyleBall ? 148 : 285, sStyleBall ? 44 : 85) == SUI_HIT_IVTOGGLE);
            sv.pressed = SUI_HIT_IVTOGGLE; settle_summary(&so, &sv); so = sv;
            sv.pressed = -1; sv.ivView = 0; settle_summary(&so, &sv); so = sv;
            assert(CtrSummaryUi_Hit(&sv, sStyleBall ? 148 : 285, sStyleBall ? 44 : 85) == SUI_HIT_IVTOGGLE);
            sv.data.page = SUI_PAGE_SKILLS; names(sv.data.exp, 12, "128000"); names(sv.data.nextExp, 12, "4651");   /* Medium Fast, level 50: 125000 -> 132651, 42% */
            settle_summary(&so, &sv); so = sv; put(out, "21b_summary_exp");
            names(sv.data.level, 8, "5"); names(sv.data.exp, 12, "135"); names(sv.data.nextExp, 12, "10");   /* Medium Fast: 125 -> 216 */
            settle_summary(&so, &sv); so = sv;
            names(sv.data.level, 8, "100"); names(sv.data.exp, 12, "1000000"); names(sv.data.nextExp, 12, "0");   /* full bar, no next */
            settle_summary(&so, &sv); so = sv; put(out, "21c_summary_exp_100");
            names(sv.data.level, 8, "50"); names(sv.data.exp, 12, "125000"); names(sv.data.nextExp, 12, "4200");
            sv.data.page = SUI_PAGE_MOVES; settle_summary(&so, &sv); so = sv;
            assert(CtrSummaryUi_Hit(&sv, sStyleBall ? 148 : 285, sStyleBall ? 44 : 85) != SUI_HIT_IVTOGGLE);
        }
        sv.loading = 1; settle_summary(&so, &sv);
    }

    /* The red of PokeTouch: nothing of the shared navy theme may remain on any state. */
#ifndef BATTLE_UI_BEFORE
    {
        static const uint16_t navy[] = {UI_BG, UI_BG_TOP, UI_OUTLINE, UI_PANEL, UI_PANEL_HI, UI_BORDER,
                                        UI_BORDER_LIT, UI_SEPARATOR, UI_TEXT_SH, UI_TEXT_DIM,
                                        UI_RGB(34, 56, 100)};      /* (UI_PANEL_LO and UI_HP_TRACK are left out: the Llama slate pieces, #14182c and #20263f, squeeze to them) */
        CtrBattleView s = v;
        int states[] = {BUI_IDLE, BUI_ACTION, BUI_MOVE, BUI_TARGET, BUI_SAFARI, BUI_BAG, BUI_PARTY};

        for (size_t i = 0; i < sizeof(states) / sizeof(states[0]); ++i) {
            s.state = (uint8_t)states[i];
            { static CtrBattleView c_; c_ = s; CtrTextCase_Battle(&c_); CtrBattleUi_Draw(canvas, &c_); }
            if (states[i] == BUI_MOVE || states[i] == BUI_IDLE || states[i] == BUI_ACTION)
                continue;                  /* these screens are their artwork, whatever colours it holds */
            for (int n = 0; n < W * H; ++n)
                for (size_t j = 0; j < sizeof(navy) / sizeof(navy[0]); ++j)
                    /* The Llama ball tray (on the screens with the balls on top) and the Bag's scroll rail are slate gradients whose steps, squeezed
                     * to RGB565, land on a navy colour or two: their boxes are not looked at. */
                    if (canvas[n] == navy[j]
                        && !(states[i] != BUI_BAG && states[i] != BUI_PARTY && n / H >= 62 && n / H < 62 + 196 && H - 1 - n % H >= 5 && H - 1 - n % H < 30)
                        && !(states[i] == BUI_BAG && n / H >= 181 && n / H < 191 && H - 1 - n % H >= 58 && H - 1 - n % H < 152)) {
                        fprintf(stderr, "state %d keeps the navy theme colour %04x at %d\n", states[i], navy[j], n);
                        assert(0);
                    }
            assert(CtrPokeTouch_Style() || at(1, 100) == EMBER_BG(1, 100) || at(1, 100) == PT_RED_BG);   /* the ember backdrop, or the flat red not yet redone */
        }
        {
            CtrSummaryUiView sv;

            memset(&sv, 0, sizeof(sv));
            sv.pressed = -1; sv.data.ready = 1; sv.data.typeIds[0] = 10; sv.data.typeIds[1] = 2; sv.data.hpCur = 90; sv.data.hpMax = 150;
            for (int page = 0; page < 4; ++page) {
                sv.data.page = page;
                { CtrSummaryUiView c_ = sv; CtrTextCase_Summary(&c_.data); CtrSummaryUi_Draw(canvas, &c_); }
                for (int n = 0; n < W * H; ++n)
                    for (size_t j = 0; j < sizeof(navy) / sizeof(navy[0]); ++j)
                        if (canvas[n] == navy[j]) {
                            fprintf(stderr, "summary page %d keeps the navy theme colour %04x at %d\n", page, navy[j], n);
                            assert(0);
                        }
                assert(CtrPokeTouch_Style() || at(1, 100) == EMBER_BG(1, 100));
            }
        }
    }
#endif
    if (argc > 1)
        printf("hits %08x\nmask %08x\n", sHitCrc, sMaskCrc);
    puts("PASS battle ui");
    return 0;
}
