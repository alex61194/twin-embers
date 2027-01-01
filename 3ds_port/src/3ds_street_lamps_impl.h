/* The street lamps, part of 3ds_video.c (included there, in this place; kept apart for the 256 KiB source limit).
 * Uses the compositor's own state; not a header of its own. Where they stand and what they look like:
 * 3ds_street_lamps.h. */

/*
 * A lamp is drawn as the game draws anything taller than a tile: its post with the map under the people (after BG2),
 * its head with the layer over them (after BG1), so whoever stands in front covers the post and whoever walks behind
 * goes under the head. Post and head go through the hour like the map. Over all of it come the lights of a lit lamp: a
 * pool on the ground, which multiplies what is
 * there (the ground gets the colours of its day back, more red than blue: a multiply keeps its texture where an added
 * light would fog it), and a soft halo around the head, added.
 */
#define LAMPS_MAX 32
#define LAMP_POOL_W 96
#define LAMP_POOL_H 56
#define LAMP_HALO 48
#define LAMP_TEX 64
/* A beacon is the map's own: only its light is drawn here. */
static struct { int16_t x, y; bool beacon; } sLamps[LAMPS_MAX];
static unsigned sLampCount;
/* The lamp at (0, 0), its lit glass at (16, 0), a beacon's dome at (32, 0); the pool at (0, 0) and the halo at (0, 64). */
static C3D_Tex sLampTex, sLampLightTex;
static bool sLampReady, sLampFailed;

void CtrVideo_ClearStreetLamps(void) { sLampCount = 0; }

void CtrVideo_AddStreetLamp(int x, int y, bool beacon)
{
    if (sLampCount >= LAMPS_MAX) return;
    sLamps[sLampCount].x = (int16_t)x;
    sLamps[sLampCount].beacon = beacon;
    sLamps[sLampCount++].y = (int16_t)y;
}

static bool LampPrepare(void)
{
    uint32_t *texels;

    if (sLampReady) return true;
    if (sLampFailed) return false;
    if (!C3D_TexInit(&sLampTex, LAMP_TEX, LAMP_TEX, GPU_RGBA8)) { sLampFailed = true; return false; }
    if (!C3D_TexInit(&sLampLightTex, 128, 128, GPU_RGBA8))
    {
        C3D_TexDelete(&sLampTex);
        sLampFailed = true;
        return false;
    }
    memset(sLampTex.data, 0, LAMP_TEX * LAMP_TEX * 4);
    memset(sLampLightTex.data, 0, 128 * 128 * 4);
    C3D_TexSetFilter(&sLampTex, GPU_NEAREST, GPU_NEAREST);
    C3D_TexSetFilter(&sLampLightTex, GPU_LINEAR, GPU_LINEAR);
    texels = (uint32_t *)sLampTex.data;
    for (unsigned y = 0; y < CTR_LAMP_HEIGHT; ++y)
        for (unsigned x = 0; x < CTR_LAMP_WIDTH; ++x)
        {
            texels[CtrVideo_Texel(x, y, LAMP_TEX)] = CtrStreetLamp_Pixel(x, y);
            texels[CtrVideo_Texel(16 + x, y, LAMP_TEX)] = CtrStreetLamp_Glass(x, y);
        }
    texels = (uint32_t *)sLampLightTex.data;
    /* Both fade to nothing at their edge: the bell less its value there. */
    for (unsigned y = 0; y < LAMP_POOL_H; ++y)
        for (unsigned x = 0; x < LAMP_POOL_W; ++x)
        {
            float dx = ((float)x + 0.5f) / (LAMP_POOL_W / 2) - 1.0f, dy = ((float)y + 0.5f) / (LAMP_POOL_H / 2) - 1.0f;
            float light = (expf(-2.3f * (dx * dx + dy * dy)) - 0.1f) / 0.9f;

            if (light <= 0.0f) continue;
            texels[CtrVideo_Texel(x, y, 128)] = (unsigned)(161.0f * light) << 24 | (unsigned)(102.0f * light) << 16
                                              | (unsigned)(18.0f * light) << 8 | 255u;
        }
    for (unsigned y = 0; y < LAMP_HALO; ++y)
        for (unsigned x = 0; x < LAMP_HALO; ++x)
        {
            float dx = ((float)x + 0.5f) / (LAMP_HALO / 2) - 1.0f, dy = ((float)y + 0.5f) / (LAMP_HALO / 2) - 1.0f;
            float light = (expf(-4.5f * (dx * dx + dy * dy)) - 0.011f) / 0.989f;

            if (light <= 0.0f) continue;
            texels[CtrVideo_Texel(x, 64 + y, 128)] = 0xffc55a00u | (unsigned)(102.0f * light);
        }
    C3D_TexFlush(&sLampTex);
    C3D_TexFlush(&sLampLightTex);
    sLampReady = true;
    return true;
}

/* Where lamp i's metatile is on the screen (GBA coordinates), on a layer's own scroll; false when out of sight. */
static bool LampAt(unsigned i, unsigned bg, int *x, int *y)
{
    *x = CtrStreetLamp_Snap(sLamps[i].x, Reg(0x10 + bg * 4));
    *y = CtrStreetLamp_Snap(sLamps[i].y, Reg(0x12 + bg * 4));
    return *x > VIEW_LEFT - 64 && *x < VIEW_RIGHT + 48 && *y > VIEW_TOP - 48 && *y < VIEW_BOTTOM + 48;
}

/* How far a field layer is faded, and towards what colour (as DrawDayNightGlass). */
static float LampFade(unsigned bg, uint32_t *to)
{
    bool white;
    float toward = LayerBrightness(bg, &white);

    *to = white ? 0xffffffu : 0;
    if (sFadeBaseValid && sFadeCoeff && Min(sFadeCoeff, 16u) / 16.0f > toward)
    {
        uint32_t rgb = CtrVideo_RGBA8(sFadeTarget, true);

        toward = Min(sFadeCoeff, 16u) / 16.0f;
        *to = C2D_Color32(rgb >> 24, rgb >> 16, rgb >> 8, 0);
    }
    return toward;
}

static bool LampsShown(void) { return sLampCount && sFieldLayers && sDayNightRequested && LampPrepare(); }

/* After BG2 the posts, after BG1 the heads. */
static void DrawStreetLamps(unsigned bg, bool effects)
{
    unsigned top = bg == 1 ? 0 : CTR_LAMP_HEAD, rows = bg == 1 ? CTR_LAMP_HEAD : CTR_LAMP_HEIGHT - CTR_LAMP_HEAD;
    const Tex3DS_SubTexture post = {CTR_LAMP_WIDTH, rows, 0, 1.0f - top / (float)LAMP_TEX,
                                   CTR_LAMP_WIDTH / (float)LAMP_TEX, 1.0f - (top + rows) / (float)LAMP_TEX};
    C2D_ImageTint tint;
    bool begun = false;
    float toward;
    uint32_t to;

    if ((bg != 1 && bg != 2) || !LampsShown()) return;
    toward = LampFade(bg, &to);
    C2D_PlainImageTint(&tint, to | 255u << 24, toward);
    for (unsigned i = 0; i < sLampCount; ++i)
    {
        int x, y;

        if (sLamps[i].beacon || !LampAt(i, bg, &x, &y)) continue;
        if (!begun)
        {
            Blend(bg, effects, false);
            ViewBase();
            begun = true;
        }
        ++sStats.tiles;
        C2D_DrawImageAt((C2D_Image){&sLampTex, &post}, x + 8 - CTR_LAMP_WIDTH / 2 + CTR_VIEW_X + sLayerShift,
                        y + 15 - CTR_LAMP_HEIGHT + (int)top + CTR_VIEW_Y, 0, &tint, 1.0f, 1.0f);
    }
}

/* The beacons' dome lit, 16x16 at (32, 0) of the lamps' texture: the map's own two tiles (and their mirror), each of
 * the dome's greys a step of lamplight, so it keeps its shape. Made from what is in the tile memory, again if that
 * changes. */
static void BeaconDome(void)
{
    static const uint16_t dome[2] = {1u << 1 | 1u << 2 | 1u << 4, 1u << 2 | 1u << 3};
    static const uint32_t light[5] = {0, 0xfff6ccffu, 0xffdc8cffu, 0xf7b85cffu, 0xd68c42ffu};
    static uint8_t made[2][32];
    static bool ready;
    const uint8_t *tiles[2];
    unsigned chars = ((Reg(10) >> 2) & 3) * 0x4000u;

    for (unsigned t = 0; t < 2; ++t) tiles[t] = sMemory.vram + chars + kCtrBeaconTiles[t] * 32u;
    if (ready && !memcmp(made[0], tiles[0], 32) && !memcmp(made[1], tiles[1], 32)) return;
    for (unsigned y = 0; y < 16; ++y)
        for (unsigned x = 0; x < 8; ++x)
        {
            unsigned index = tiles[y / 8][(y & 7) * 4 + x / 2] >> ((x & 1) * 4) & 15;
            uint32_t color = dome[y / 8] >> index & 1 ? light[index] : 0;

            ((uint32_t *)sLampTex.data)[CtrVideo_Texel(32 + x, y, LAMP_TEX)] = color;
            ((uint32_t *)sLampTex.data)[CtrVideo_Texel(47 - x, y, LAMP_TEX)] = color;
        }
    C3D_TexFlush(&sLampTex);
    for (unsigned t = 0; t < 2; ++t) memcpy(made[t], tiles[t], 32);
    ready = true;
}

/*
 * The lights of the lit lamps, on what the frame has so far: once everything of the map is drawn (after BG1), or, with
 * the depth planes composed apart, at the end of each plane. Drawn any earlier they miss what BG1 covers, and a thing
 * two metatiles tall was lit up to a straight line across its middle. The glass comes last, over the halo, or the
 * light would burn its colours out.
 */
static void DrawStreetLampLights(unsigned mask, unsigned priority)
{
    static const Tex3DS_SubTexture pool = {LAMP_POOL_W, LAMP_POOL_H, 0, 1, LAMP_POOL_W / 128.0f, 1 - LAMP_POOL_H / 128.0f};
    static const Tex3DS_SubTexture halo = {LAMP_HALO, LAMP_HALO, 0, 0.5f, LAMP_HALO / 128.0f, 0.5f - LAMP_HALO / 128.0f};
    static const Tex3DS_SubTexture glass = {CTR_LAMP_WIDTH, CTR_LAMP_HEIGHT, 16 / (float)LAMP_TEX, 1,
                                           (16 + CTR_LAMP_WIDTH) / (float)LAMP_TEX, 1 - CTR_LAMP_HEIGHT / (float)LAMP_TEX};
    static const Tex3DS_SubTexture dome = {16, 16, 0.5f, 1, 0.75f, 0.75f};
    float strength;
    uint32_t to;

    if (priority < 1 || (priority > 1 && (sPriorityMask & (1u << (priority - 1))))) return;
    if (!sDayNightLit || !(mask & 4) || !(Reg(0) & 0x400) || !LampsShown()) return;
    strength = sDayNightLit / 256.0f * (1.0f - LampFade(2, &to));
    if (strength <= 0.0f) return;
    /* The pool, the halo, and with BG1 the glass. */
    for (unsigned pass = 0; pass < (priority == 1 && (mask & 2) ? 3u : 2u); ++pass)
    {
        C2D_ImageTint tint;
        bool begun = false;

        /* The pool is as strong as its colour, the others as their alpha. */
        if (!pass) C2D_PlainImageTint(&tint, C2D_Color32(0, 0, 0, 255), 1.0f - strength);
        else C2D_AlphaImageTint(&tint, strength);
        for (unsigned i = 0; i < sLampCount; ++i)
        {
            bool beacon = sLamps[i].beacon;
            int x, y;

            if (!LampAt(i, 2, &x, &y)) continue;
            if (!begun)
            {
                DayNightEnvOff();
                C2D_Flush();
                ViewBase();
                C3D_AlphaTest(true, GPU_GREATER, 0);
                /* The screen's own colour times (1 + the pool's), the halo added, the glass over; the alpha stays. */
                C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, pass ? GPU_SRC_ALPHA : GPU_DST_COLOR,
                               pass == 2 ? GPU_ONE_MINUS_SRC_ALPHA : GPU_ONE, GPU_ZERO, GPU_ONE);
                begun = true;
            }
            x += CTR_VIEW_X;
            y += CTR_VIEW_Y;
            if (pass == 2)
            {
                if (beacon) BeaconDome();
                ++sStats.tiles;
                if (beacon) C2D_DrawImageAt((C2D_Image){&sLampTex, &dome}, x - 8 + sLayerShift, y - 16, 0, &tint, 1.0f, 1.0f);
                else C2D_DrawImageAt((C2D_Image){&sLampTex, &glass}, x + 8 - CTR_LAMP_WIDTH / 2 + sLayerShift,
                                     y + 15 - CTR_LAMP_HEIGHT, 0, &tint, 1.0f, 1.0f);
                continue;
            }
            /* A lamp stands in the middle of its metatile, a beacon on the side of it. */
            x += beacon ? 0 : 8;
            if (!pass)
                /* Twice: one multiply can no more than double, and the night takes red down to under a third. */
                for (unsigned twice = 0; twice < 2; ++twice)
                {
                    ++sStats.tiles;
                    C2D_DrawImageAt((C2D_Image){&sLampLightTex, &pool}, x - LAMP_POOL_W / 2 + sLayerShift,
                                    y + 17 - LAMP_POOL_H / 2, 0, &tint, 1.0f, 1.0f);
                }
            else
            {
                ++sStats.tiles;
                C2D_DrawImageAt((C2D_Image){&sLampLightTex, &halo}, x - LAMP_HALO / 2 + sLayerShift,
                                y + (beacon ? -8 : 15 - CTR_LAMP_HEIGHT + CTR_LAMP_LIGHT) - LAMP_HALO / 2, 0, &tint, 1.0f, 1.0f);
            }
        }
        if (!begun) return;
        C2D_Flush();
        BlendForget();
    }
}
