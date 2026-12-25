/* Host test + preview for the field 3D prototype math. Writes a PPM when given a path. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "3ds_field3d.h"

#define W 400
#define H 240
static unsigned char img[W * H * 3];

/* Procedural stand-in for a map layer: 16 px metatiles, a "house" block. */
static void Ground(int px, int py, unsigned char *rgb)
{
    int tx = px >> 4, ty = py >> 4;
    int house = tx >= 4 && tx < 8 && ty >= -6 && ty < -3;
    int path = tx == 2 || ty == 3;
    rgb[0] = house ? 170 : path ? 214 : 96;
    rgb[1] = house ? 70 : path ? 190 : 170;
    rgb[2] = house ? 60 : path ? 140 : 80;
    if (((tx + ty) & 1) && !house && !path) rgb[1] += 14;
    if ((px & 15) == 0 || (py & 15) == 0) { rgb[0] /= 2; rgb[1] /= 2; rgb[2] /= 2; }
}

int main(int argc, char **argv)
{
    CtrField3dCam cam = CtrField3d_DefaultCam();
    float sx, sy, sc, sx2, sy2, sc2;
    int rows = 0, y, x;

    /* The look-at point projects to the principal row; farther points go up. */
    assert(CtrField3d_Project(&cam, 0, 0, 0, &sx, &sy, &sc));
    assert(fabsf(sx - cam.cx) < 0.01f && fabsf(sy - cam.cy) < 0.01f);
    assert(CtrField3d_Project(&cam, 0, 64, 0, &sx2, &sy2, &sc2) && sy2 < sy && sc2 < sc);
    assert(CtrField3d_Project(&cam, 0, 0, 24, &sx2, &sy2, &sc2) && sy2 < sy);   /* height goes up */
    /* Row and projection agree: the ground point of a row projects back to it. */
    for (y = 0; y < H; ++y)
    {
        CtrField3dRow r = CtrField3d_Row(&cam, y, 400.0f);
        if (!r.ground) continue;
        ++rows;
        assert(CtrField3d_Project(&cam, 0, r.v, 0, &sx, &sy, &sc));
        assert(fabsf(sy - ((float)y + 0.5f)) < 0.05f && fabsf(sc - r.scale) < 0.01f);
    }
    assert(rows > 120 && rows <= H);
    printf("ground rows: %d of %d, strips per frame per layer = %d\n", rows, H, rows);

    if (argc > 1)
    {
        FILE *f = fopen(argv[1], "wb");
        float bx, by, bs, tx, ty, ts;
        for (y = 0; y < H; ++y)
        {
            CtrField3dRow r = CtrField3d_Row(&cam, y, 520.0f);
            for (x = 0; x < W; ++x)
            {
                unsigned char *o = img + (y * W + x) * 3;
                if (!r.ground) { o[0] = 40; o[1] = 36; o[2] = 70; continue; }
                Ground((int)floorf((x - cam.cx) / r.scale), (int)floorf(r.v), o);
            }
        }
        /* house walls stood upright on its ground footprint (u 64..128 px, v -96..-48) */
        for (x = 64; x < 128; ++x)
        {
            CtrField3d_Project(&cam, (float)x, -48, 0, &bx, &by, &bs);
            CtrField3d_Project(&cam, (float)x, -48, 40, &tx, &ty, &ts);
            for (y = (int)ty; y < (int)by; ++y)
                if (y >= 0 && y < H && (int)bx >= 0 && (int)bx < W)
                { unsigned char *o = img + (y * W + (int)bx) * 3; o[0] = 225; o[1] = 215; o[2] = 190; }
        }
        /* a billboard "player" at the look-at point, 24 px tall */
        CtrField3d_Project(&cam, 0, 0, 0, &bx, &by, &bs);
        CtrField3d_Project(&cam, 0, 0, 24, &tx, &ty, &ts);
        for (y = (int)ty; y < (int)by; ++y) for (x = -(int)(6 * bs); x < (int)(6 * bs); ++x)
        { unsigned char *o = img + (y * W + (int)bx + x) * 3; o[0] = 230; o[1] = 40; o[2] = 40; }
        fprintf(f, "P6\n%d %d\n255\n", W, H);
        fwrite(img, 1, sizeof img, f);
        fclose(f);
    }
    return 0;
}
