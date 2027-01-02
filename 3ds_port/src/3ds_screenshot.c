/* SCREENSHOT: see include/3ds_screenshot.h. */
#include <string.h>
#include "3ds_screenshot.h"
#ifdef __DEVKITARM__
#include <3ds.h>
#include <sys/stat.h>
#endif

static void Le32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24); }

/* The pixel (x, y) of a screen 240 high, as blue, green and red. */
static void Pixel(const uint8_t *fb, int format, int x, int y, uint8_t *bgr)
{
    size_t at = (size_t)x * 240 + (size_t)(239 - y);

    if (format == CTR_SHOT_BGR8) {
        bgr[0] = fb[at * 3];
        bgr[1] = fb[at * 3 + 1];
        bgr[2] = fb[at * 3 + 2];
    } else {
        unsigned v = (unsigned)fb[at * 2] | ((unsigned)fb[at * 2 + 1] << 8);

        bgr[0] = (uint8_t)(((v & 31u) * 255u + 15u) / 31u);
        bgr[1] = (uint8_t)((((v >> 5) & 63u) * 255u + 31u) / 63u);
        bgr[2] = (uint8_t)((((v >> 11) & 31u) * 255u + 15u) / 31u);
    }
}

int CtrShot_WriteBmp(FILE *file, const uint8_t *top, int topFormat, const uint8_t *bottom, int bottomFormat)
{
    uint8_t header[54], row[CTR_SHOT_W * 3];
    const uint32_t bytes = (uint32_t)CTR_SHOT_W * CTR_SHOT_H * 3u;      /* 400 * 3 is a multiple of 4: no padding */

    if (!file || !top || !bottom)
        return 0;
    memset(header, 0, sizeof(header));
    header[0] = 'B';
    header[1] = 'M';
    Le32(header + 2, 54u + bytes);
    Le32(header + 10, 54u);
    Le32(header + 14, 40u);
    Le32(header + 18, CTR_SHOT_W);
    Le32(header + 22, CTR_SHOT_H);                  /* positive: the rows come bottom to top */
    header[26] = 1;
    header[28] = 24;
    Le32(header + 34, bytes);
    if (fwrite(header, 1, sizeof(header), file) != sizeof(header))
        return 0;
    for (int y = CTR_SHOT_H - 1; y >= 0; --y) {
        memset(row, 0, sizeof(row));
        if (y < CTR_SHOT_TOP_H)
            for (int x = 0; x < CTR_SHOT_W; ++x)
                Pixel(top, topFormat, x, y, row + x * 3);
        else {
            int by = y - CTR_SHOT_TOP_H, margin = (CTR_SHOT_W - CTR_SHOT_BOTTOM_W) / 2;

            for (int x = 0; x < CTR_SHOT_BOTTOM_W; ++x)
                Pixel(bottom, bottomFormat, x, by, row + (margin + x) * 3);
        }
        if (fwrite(row, 1, sizeof(row), file) != sizeof(row))
            return 0;
    }
    return 1;
}

void CtrShot_Name(unsigned n, char *out, size_t size)
{
    snprintf(out, size, "shot-%04u.bmp", n % 10000u);
}

#ifdef __DEVKITARM__
#define SHOT_DIR "sdmc:/3ds/twinembers/screenshots"

int CtrShot_Capture(void)
{
    u16 topW, topH, botW, botH;
    const uint8_t *top = gfxGetFramebuffer(GFX_TOP, GFX_LEFT, &topW, &topH);
    const uint8_t *bottom = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, &botW, &botH);
    char path[96], name[24];
    FILE *file = NULL;
    int ok;

    if (!top || !bottom || topH != 240 || botH != 240)
        return 0;
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/twinembers", 0777);
    mkdir(SHOT_DIR, 0777);
    for (unsigned n = 1; n < 10000; ++n) {
        CtrShot_Name(n, name, sizeof(name));
        snprintf(path, sizeof(path), "%s/%s", SHOT_DIR, name);
        file = fopen(path, "rb");
        if (!file)
            break;
        fclose(file);
    }
    file = fopen(path, "wb");
    if (!file)
        return 0;
    /* The top screen's target is RGB8 (citro2d's own) and the bottom's RGB565 (see 3ds_video.c): the screens' formats as the console was set up. */
    ok = CtrShot_WriteBmp(file, top, gfxGetScreenFormat(GFX_TOP) == GSP_BGR8_OES ? CTR_SHOT_BGR8 : CTR_SHOT_RGB565,
                          bottom, gfxGetScreenFormat(GFX_BOTTOM) == GSP_BGR8_OES ? CTR_SHOT_BGR8 : CTR_SHOT_RGB565);
    fclose(file);
    return ok;
}
#endif
