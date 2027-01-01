/* SCREENSHOT: the BMP's header and where each screen's pixels land. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "3ds_screenshot.h"

static uint32_t Rd32(const uint8_t *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

int main(void)
{
    static uint8_t top[400 * 240 * 3], bottom[320 * 240 * 2];
    const char *path = "build/screenshot_test.bmp";
    FILE *file = fopen(path, "wb");
    uint8_t *bmp;
    long size;

    /* Top: the screen's top-left pixel (x 0, y 0) is the last pixel of column 0; make it blue=1, green=2, red=3. */
    top[(0 * 240 + 239) * 3] = 1; top[(0 * 240 + 239) * 3 + 1] = 2; top[(0 * 240 + 239) * 3 + 2] = 3;
    /* Bottom: its bottom-right pixel (x 319, y 239) is the first of the last column: pure red in 565. */
    bottom[(319 * 240 + 0) * 2] = 0x00; bottom[(319 * 240 + 0) * 2 + 1] = 0xF8;
    assert(file != NULL && CtrShot_WriteBmp(file, top, CTR_SHOT_BGR8, bottom, CTR_SHOT_RGB565));
    fclose(file);
    file = fopen(path, "rb");
    assert(file != NULL);
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    rewind(file);
    bmp = malloc((size_t)size);
    assert(bmp && fread(bmp, 1, (size_t)size, file) == (size_t)size);
    fclose(file);
    assert(size == 54 + 400 * 480 * 3 && bmp[0] == 'B' && bmp[1] == 'M');
    assert(Rd32(bmp + 2) == (uint32_t)size && Rd32(bmp + 10) == 54 && Rd32(bmp + 18) == 400 && Rd32(bmp + 22) == 480 && bmp[28] == 24);
    /* Rows run bottom to top: the file's first row is the bottom screen's last; the last row is the top screen's first. */
    {
        const uint8_t *first = bmp + 54, *last = bmp + 54 + 479 * 1200;

        assert(first[0] == 0 && first[1] == 0 && first[2] == 0);                              /* the margin left of the bottom screen is black */
        assert(first[(40 + 319) * 3] == 0 && first[(40 + 319) * 3 + 1] == 0 && first[(40 + 319) * 3 + 2] == 255);   /* the red pixel, in BGR */
        assert(last[0] == 1 && last[1] == 2 && last[2] == 3);
    }
    {
        char name[24];

        CtrShot_Name(7, name, sizeof(name));
        assert(strcmp(name, "shot-0007.bmp") == 0);
    }
    assert(!CtrShot_WriteBmp(NULL, top, 0, bottom, 1));
    free(bmp);
    remove(path);
    printf("screenshot_test ok\n");
    return 0;
}
