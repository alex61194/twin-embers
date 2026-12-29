/* The intro's background layers on the 400x240 canvas: its scenery widened to the canvas's sides, its single pictures placed whole.
 * Part of 3ds_video.c (included there, in this place; kept apart for the 256 KiB source limit), whose statics it uses. */

/*
 * A text background of the intro is its own map, and the GBA only showed the first 240 columns of it. The map is 256
 * wide (or 512): its columns 240..255 are real FireRed data that the old screen never reached, so they are shown as
 * they are (Nidorino's rump and the grass in scene 2 live there), and nothing is drawn where the map ends, which on the
 * hardware is where it wraps. Objects stay on the GBA's own screen (bg < 0); a scenery layer is composed by
 * DrawIntroBgTex and is not clipped here.
 */
static int IntroMapWidth(int bg)
{
    int width = (Reg(8 + bg * 2) & 0x4000) ? 512 : 256;

    return width < VIEW_RIGHT ? width : VIEW_RIGHT;
}

/*
 * Where a background's own map ends and the scene has nothing of it, a layer FireRed's map has no more columns for
 * (scene 2's Nidorino stands in grass that runs on) can be told to go on with its last tile column: complete tiles of
 * the same map, background only, never a smeared pixel and never a piece of the Pokemon (the last column holds only
 * grass). Anything else simply ends where its map does, as on the hardware.
 */
static unsigned sIntroEdgeFill;

static int IntroMapRight(int bg)
{
    return (sIntroEdgeFill & (1u << bg)) ? VIEW_RIGHT : IntroMapWidth(bg);
}

/*
 * The fight's Gengar is BG0, a 256-column map with him in its left part, and he walks on from the right by its scroll.
 * Where the GBA lets that map wrap (and hides the piece that comes round with window 0), here it is one picture that
 * comes from past the canvas's right side, so it is placed whole: its first column is on stage column 256 - scroll.
 * intro.c starts the scroll CTR_INTRO_MARGIN columns earlier, below zero; the attack leans it a little past 256.
 */
static bool IntroWalkOn(int bg)
{
    return sIntro && sNativeIntroScene == CTR_INTRO_SCENE3 && bg == 0;
}

static int IntroWalkOnX(int bg)
{
    int scroll = Reg(0x10 + bg * 4) & 511;

    return 256 - (scroll >= 384 ? scroll - 512 : scroll);
}

/* Native canvas padding consists of complete edge tiles, never magnified pixels. */
static int IntroSpan(int p, int end, int first, int last, bool repeat, int *source)
{
    int length = end - p;
    *source = p;
    if (repeat) return length;
    if (p < first || p >= last)
    {
        int edge = p < first ? first : last;
        int phase = ((p - edge) % 8 + 8) % 8;
        *source = (p < first ? first : last - 8) + phase;
        if (length > 8 - phase) length = 8 - phase;
        if (p < first && length > first - p) length = first - p;
    }
    else if (length > last - p) length = last - p;
    return length;
}

static void IntroBlit(unsigned bg, int x0, int x1, int y0, int y1, int sx, int sy);

static bool DrawIntroBgTex(unsigned bg)
{
    if (!sIntro) return false;
    bool textured = LayerDrawable(bg);
    bool scenery = (sIntroBackgrounds & (1u << bg)) != 0;
    if (!scenery)
    {
        if (IntroWalkOn(bg))
        {
            int x = IntroWalkOnX(bg);

            ViewBase();
            IntroBlit(bg, x, x + 256, 0, 160, -(int)(Reg(0x10 + bg * 4) & 511), 0);
            return true;
        }
        if (!textured) return false;
        int width = IntroMapWidth(bg);

        ViewBase();
        DrawLayerRect(bg, 0, width, 0, 160, 0, 0, 1, 1, false, 0, 160);
        if ((sIntroEdgeFill & (1u << bg)) && !(Reg(0x10 + bg * 4) & 255) && width == 256)
            for (int x = width; x < sClipX1; x += 8)
                DrawLayerRect(bg, x, x + 8, 0, 160, width - 8, 0, 1, 1, false, 0, 160);
        return true;
    }
    int viewX = sViewX, viewY = sViewY;
    unsigned baseX = Reg(0x10 + bg * 4) & 511, baseY = Reg(0x12 + bg * 4) & 511;
    bool lines = (sLineMask & (3u << (bg * 2))) != 0;
    bool repeat = (sIntroRepeat & (1u << bg)) != 0;
    ViewBase();
    for (int y = sClipY0, h; y < sClipY1; y += h)
    {
        int sy;
        h = IntroSpan(y, sClipY1, sIntroTop, sIntroBottom, false, &sy);
        if (lines) h = 1;
        unsigned ox = LineValue(bg * 2, sy, baseX), oy = LineValue(bg * 2 + 1, sy, baseY);
        for (int x = sClipX0, w; x < sClipX1; x += w)
        {
            int sx;
            w = IntroSpan(x, sClipX1, 0, 240, repeat, &sx);
            if (textured)
            {
                DrawLayerRect(bg, x, x + w, y, y + h,
                              sx + (int)ox - (int)baseX, sy + (int)oy - (int)baseY,
                              1, 1, false, 0, 160);
            }
            else
            {
                C2D_Flush();
                Scissor(x, y, x + w, y + h);
                int fx = sx + (int)ox - (int)baseX, fy = sy + (int)oy - (int)baseY;
                sViewX = viewX + x - fx;
                sViewY = viewY + y - fy;
                DrawTextSpan(bg, fx, fx + w, fy, fy + h);
                C2D_Flush();
                sViewX = viewX; sViewY = viewY;
            }
        }
    }
    if (!textured) RestoreScissor();
    return true;
}
