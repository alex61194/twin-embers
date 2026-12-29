#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "3ds_video.h"
#include "3ds_tile_decode.h"

/* The atlas tile decoders against a pixel at a time: index 0 transparent, the entries used, and whether it changed. */
static void TestTileDecode(void)
{
    static uint16_t palette[256];
    uint32_t seed = 0x71E5u, texelWords[32] = {0};
    uint16_t *texels = (uint16_t *)texelWords;
    uint16_t before[64], expected[64];

    for (unsigned run = 0; run < 20000; ++run)
    {
        uint8_t source[64];
        uint32_t used[8] = {0}, expectedUsed[8] = {0};
        bool color256 = run & 1, changed;

        if (run % 16 == 0)
            for (unsigned i = 0; i < 256; ++i)
                palette[i] = (uint16_t)((seed = seed * 1664525u + 1013904223u) >> 16 | 1);
        if (run % 5)
        {
            unsigned kinds = 1 + run % 7 * 40;

            for (unsigned i = 0; i < 64; ++i)
                source[i] = (uint8_t)(((seed = seed * 1664525u + 1013904223u) >> 20) % kinds);
        }
        else
            memset(source, run % 3 ? 0x31 : 0, sizeof(source));
        memcpy(before, texels, sizeof(before));
        for (unsigned y = 0; y < 8; ++y)
            for (unsigned x = 0; x < 8; ++x)
            {
                unsigned index = color256 ? source[y * 8 + x] : source[y * 4 + x / 2] >> (x & 1) * 4 & 15;

                expected[CtrVideo_Texel(x, y, 8)] = index ? palette[index] : 0;
                if (index) expectedUsed[index / 32] |= 1u << (index & 31);
            }
        changed = color256 ? CtrTile_Decode8(source, palette, texels, used)
                           : CtrTile_Decode4(source, palette, texels, used);
        assert(memcmp(texels, expected, sizeof(expected)) == 0);
        assert(memcmp(used, expectedUsed, sizeof(used)) == 0);
        assert(changed == (memcmp(before, expected, sizeof(expected)) != 0));
        changed = color256 ? CtrTile_Decode8(source, palette, texels, used)
                           : CtrTile_Decode4(source, palette, texels, used);
        assert(!changed);
    }
}

int main(void)
{
    TestTileDecode();
    /* All GBA colours survive the reduced atlas format, including black's
     * opaque alpha (transparent index zero is handled separately). */
    assert(CtrVideo_RGBA5551(0x001f) == 0xf801);
    assert(CtrVideo_RGBA5551(0x03e0) == 0x07c1);
    assert(CtrVideo_RGBA5551(0x7c00) == 0x003f);
    assert(CtrVideo_RGBA8(0x001f, true) == 0xff0000ff);
    assert(CtrVideo_RGBA8(0x7c00, false) == 0x0000ff00);
    for (unsigned color = 0; color < 32768; ++color)
    {
        uint16_t packed = CtrVideo_RGBA5551(color);
        assert((packed & 1) == 1);
        assert((packed >> 11) == (color & 31));
        assert(((packed >> 6) & 31) == ((color >> 5) & 31));
        assert(((packed >> 1) & 31) == ((color >> 10) & 31));
    }

    /* Every pixel maps to exactly one in-range Morton texel, and each 8x8
     * tile is contiguous: the decoder's slot*64 optimization relies on it. */
    static unsigned char seen[1024 * 1024];
    for (unsigned y = 0; y < 1024; ++y)
        for (unsigned x = 0; x < 1024; ++x)
        {
            unsigned offset = CtrVideo_Texel(x, y, 1024);
            assert(offset < sizeof(seen) && !seen[offset]);
            seen[offset] = 1;
            assert(offset / 64 == (y / 8) * 128 + x / 8);
        }
    assert(CtrVideo_Texel(1, 0, 8) == 1);
    assert(CtrVideo_Texel(0, 1, 8) == 2);
    assert(CtrVideo_Texel(4, 4, 8) == 48);

    /* Screen-block boundaries, wrapping and OBJ 1D/2D layouts. */
    assert(CtrVideo_TextMapOffset(32, 0, 0) == 0);
    assert(CtrVideo_TextMapOffset(32, 0, 1) == 0x800);
    assert(CtrVideo_TextMapOffset(0, 32, 2) == 0x800);
    assert(CtrVideo_TextMapOffset(32, 32, 3) == 0x1800);
    assert(CtrVideo_TextMapOffset(63, 63, 3) == 0x1ffe);
    for (int p = 0; p < 16; ++p)
        assert(CtrVideo_MosaicOrigin(p, 1) == p);
    assert(CtrVideo_MosaicOrigin(0, 2) == 0);
    assert(CtrVideo_MosaicOrigin(1, 2) == 0);
    assert(CtrVideo_MosaicOrigin(2, 2) == 2);
    assert(CtrVideo_MosaicOrigin(3, 4) == 0);
    assert(CtrVideo_MosaicOrigin(7, 4) == 4);
    assert(CtrVideo_MosaicOrigin(8, 4) == 8);
    /* Independent axes preserve horizontal-only and vertical-only sampling. */
    assert(CtrVideo_MosaicOrigin(7, 4) == 4 && CtrVideo_MosaicOrigin(7, 1) == 7);
    assert(CtrVideo_MosaicOrigin(7, 1) == 7 && CtrVideo_MosaicOrigin(7, 4) == 4);
    assert(CtrVideo_ObjTile(1, 1, 1, 32, true, true) == 10);
    assert(CtrVideo_ObjTile(1, 1, 1, 32, true, false) == 34);
    assert(CtrVideo_ObjTile(1023, 1, 0, 8, false, true) == 0);
    {
        static uint8_t objVram[0x8000];
        objVram[4 * 32] = 0x10; /* pixel 0 transparent, pixel 1 opaque */
        assert(!CtrVideo_ObjOpaque(objVram, 4, 0, 0, 8, false, true));
        assert(CtrVideo_ObjOpaque(objVram, 4, 1, 0, 8, false, true));
        objVram[8 * 32] = 0x25; /* 8bpp tile; index zero stays transparent */
        assert(CtrVideo_ObjOpaque(objVram, 8, 0, 0, 8, true, true));
        assert(!CtrVideo_ObjOpaque(objVram, 8, 1, 0, 8, true, true));
    }
    assert(CtrVideo_AffineReference(0x0fffff00) == -256);
    assert(CtrVideo_AffineReference(0x07ffffff) == 0x07ffffff);
    puts("PASS video decode: 32768 colours, full atlas, BG/OBJ addressing, affine sign");
    return 0;
}
