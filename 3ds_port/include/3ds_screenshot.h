#ifndef FIRERED_3DS_SCREENSHOT_H
#define FIRERED_3DS_SCREENSHOT_H

/* SCREENSHOT (the Extras page of OPTIONS): L + R + SELECT writes both screens as one 24-bit BMP of 400 x 480 (the top screen over the bottom one,
 * which is 320 wide and centred) to sdmc:/3ds/twinembers/screenshots/shot-NNNN.bmp. The encoder is plain C, tested on the host; the part that
 * reads the console's framebuffers only exists in the 3DS build. The console's framebuffers are turned columns (the screen's left edge is the
 * first column, its bottom the first pixel of each): pixel (x, y) of a screen 240 high is at (x * 240 + 239 - y). */
#include <stdint.h>
#include <stdio.h>

#define CTR_SHOT_W 400
#define CTR_SHOT_H 480
#define CTR_SHOT_TOP_H 240
#define CTR_SHOT_BOTTOM_W 320

enum { CTR_SHOT_BGR8, CTR_SHOT_RGB565 };      /* a framebuffer's pixel format: 3 bytes (blue, green, red) or 2 bytes (5-6-5, little endian) */

/* Writes the BMP to `file`: `top` is 400 x 240 in `topFormat`, `bottom` 320 x 240 in `bottomFormat`, both as the framebuffers hold them. 1 on success. */
int CtrShot_WriteBmp(FILE *file, const uint8_t *top, int topFormat, const uint8_t *bottom, int bottomFormat);

/* The file's name for the n-th shot: "shot-0001.bmp". */
void CtrShot_Name(unsigned n, char *out, size_t size);

#ifdef __DEVKITARM__
/* Reads the framebuffers now and writes the next free shot-NNNN.bmp. 1 on success. */
int CtrShot_Capture(void);
#endif

#endif
