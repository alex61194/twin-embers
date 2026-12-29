/* The save's card for the upper screen while the title's main menu is up (3ds_save_card.h), included at the end of 3ds_poketouch.c after the Poke Ball
 * pieces it is built from (3ds_ball_menus_impl.h: the white card with the dark-red edge, its strip, the badges' slots). It is painted once into its own
 * 320x240 picture whenever what it shows changes, and the compositor draws that picture centred on the top screen over the red ground. The name and the
 * play time are on the strip, the Pokedex and the place in rows, then FireRed's eight badges and the team's icons (FireRed's, their first frame). */

#define SC_X 22
#define SC_RIGHT 298

/* A label and its value on one row of the card, the value red at the right; long values are cut with "...". */
static void ScRow(const char *label, const char *value, int y)
{
    char fit[48];
    int lw = UiTextWidth(label, 1);

    UiText(label, SC_X, y + 3, BM_DIM, BM_CARD_FACE, 1, SC_RIGHT);
    Em2Fit(value, SC_RIGHT - SC_X - lw - 12, fit, sizeof(fit));
    UiTextRight(fit, SC_RIGHT, y + 3, BL_REDTXT, BM_CARD_FACE, 1);
    Fill(SC_X - 2, y + 18, SC_RIGHT - SC_X + 4, 1, BM_RULE);
}

/* The eight badges in their slots (the Trainer Card's), the ones won in FireRed's colours, and the count at the right. */
static void ScBadges(const CtrSaveCard *c, int y)
{
    static unsigned char tiles[0x400];
    static unsigned short pal[16];
    static uint8_t px[128 * 16];
    static uint16_t pal565[16];
    int ok = CtrPokeTouch_CardBadges(tiles, pal), have = 0;
    char text[16];

    if (ok) {
        FDTiles(tiles, 128, 16, px);
        FDPal(pal, pal565);
    }
    UiText(c->labelBadges, SC_X, y + 3, BM_DIM, BM_CARD_FACE, 1, SC_X + 120);
    for (int i = 0; i < 8; ++i) {
        int sx = SC_X + i * 25, sy = y + 20;

        UiRoundFill(sx, sy, 22, 22, 11, BM_RULE);
        UiRoundFill(sx + 1, sy + 1, 20, 20, 10, UI_RGB(250, 246, 244));
        if (c->badges & (1u << i)) {
            ++have;
            if (ok)
                UiImage(px + i * 16, pal565, 128, 16, 16, sx + 3, sy + 3, 1, 1);
        }
    }
    snprintf(text, sizeof(text), "%d/8", have);
    UiTextRight(text, SC_RIGHT, y + 25, BL_REDTXT, BM_CARD_FACE, 1);
}

/* The team: six slots, each Pokemon's icon in its own (an egg's is the egg's). */
static void ScTeam(const CtrSaveCard *c, int y)
{
    static unsigned char tiles[1024];
    static unsigned short pal[16];
    static uint8_t px[32 * 32];
    static uint16_t pal565[16];

    for (int i = 0; i < CTR_SAVE_CARD_TEAM; ++i) {
        int sx = SC_X + i * 47, filled = i < c->count && c->species[i];

        UiRoundFill(sx, y, 44, 44, 8, BM_RULE);
        UiRoundFill(sx + 1, y + 1, 42, 42, 7, filled ? UI_RGB(250, 246, 244) : BM_CARD_FACE);
        if (filled && CtrPokeTouch_MonIcon(c->species[i], c->personality[i], c->egg[i], tiles, pal)) {
            FDTiles(tiles, 32, 32, px);
            FDPal(pal, pal565);
            UiImage(px, pal565, 32, 32, 32, sx + 6, y + 4, 1, 1);
        }
    }
}

void CtrPokeTouch_DrawSaveCard(uint16_t *canvas, const CtrSaveCard *c)
{
    uint16_t *keep = sCanvas;
    const UiSurface *keepS = sUiS;
    char text[24];
    int y = 36;

    sCanvas = canvas;
    /* One plain red: the lower screen's ground at its top row (TsBgPrepare's red at row 0), so the two screens meet in the same colour. */
    Fill(0, 0, W, H, UI_RGB(228, 54, 46));
    BmCard(8, 8, 304, 224);
    BmStrip(10, 10, 300, c->name);
    snprintf(text, sizeof(text), "%u:%02u", (unsigned)c->hours, (unsigned)c->minutes);
    UiTextRight(text, 302, 15, EM_WHITE, BM_PILL_EDGE, 1);
    if (c->dex >= 0) {
        snprintf(text, sizeof(text), "%d", (int)c->dex);
        ScRow(c->labelDex, text, y);
        y += 26;
    }
    if (c->place[strspn(c->place, " ")]) {      /* a place the game has no name for is all blanks: no row */
        ScRow(CTR_TR("LOCATION", "LUGAR", "ORT", "LIEU"), c->place, y);
        y += 26;
    }
    ScBadges(c, y + 2);
    UiText(CTR_TR("TEAM", "EQUIPO", "TEAM", "\xC3\x89QUIPE"), SC_X, y + 53, BM_DIM, BM_CARD_FACE, 1, SC_RIGHT);
    ScTeam(c, y + 70);
    sCanvas = keep;
    sUiS = keepS;
}
