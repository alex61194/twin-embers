#ifndef FIRERED_3DS_TILE_DECODE_H
#define FIRERED_3DS_TILE_DECODE_H

#include <stdbool.h>
#include <stdint.h>

/* A GBA tile into its 64 texels of the RGBA5551 atlas (3ds_video.c) and the host test. The PICA keeps an 8x8 tile in
 * Morton order: a horizontal pair of pixels is always one 32-bit word, so a pair is written with one store, and
 * compared with what the slot held before as it goes. `palette` holds the texture colours; index 0 is transparent
 * whatever its entry says. Both return whether any texel changed and add the palette entries the tile shows to
 * `used` (a bit each, index 0 left out). */
typedef uint32_t __attribute__((may_alias)) CtrTexelPair;

/* The first word of row y; its four pairs are the words 0, 2, 8 and 10 from there. */
static const uint8_t kCtrTileRow[8] = {0, 1, 4, 5, 16, 17, 20, 21};

static inline bool CtrTile_Decode4(const uint8_t *source, const uint16_t *palette, uint16_t *texels, uint32_t *used)
{
    uint32_t colour[16], seen = 0, changed = 0;

    colour[0] = 0;
    for (unsigned i = 1; i < 16; ++i)
        colour[i] = palette[i];
    /* Written out pair by pair: gcc -O2 leaves a loop of four as a loop. */
#define CTR_TILE_PAIR(byte, word) \
    { \
        unsigned lo = source[byte] & 15, hi = source[byte] >> 4; \
        uint32_t pair = colour[lo] | colour[hi] << 16; \
        seen |= 1u << lo; \
        seen |= 1u << hi; \
        changed |= row[word] ^ pair; \
        row[word] = pair; \
    }
    for (unsigned y = 0; y < 8; ++y, source += 4)
    {
        CtrTexelPair *row = (CtrTexelPair *)texels + kCtrTileRow[y];

        CTR_TILE_PAIR(0, 0)
        CTR_TILE_PAIR(1, 2)
        CTR_TILE_PAIR(2, 8)
        CTR_TILE_PAIR(3, 10)
    }
#undef CTR_TILE_PAIR
    used[0] |= seen & ~1u;
    return changed != 0;
}

static inline bool CtrTile_Decode8(const uint8_t *source, const uint16_t *palette, uint16_t *texels, uint32_t *used)
{
    uint32_t changed = 0;

#define CTR_TILE_PAIR(byte, word) \
    { \
        unsigned left = source[byte], right = source[byte + 1]; \
        uint32_t pair = (left ? palette[left] : 0u) | (right ? (uint32_t)palette[right] << 16 : 0u); \
        used[left / 32] |= 1u << (left & 31); \
        used[right / 32] |= 1u << (right & 31); \
        changed |= row[word] ^ pair; \
        row[word] = pair; \
    }
    for (unsigned y = 0; y < 8; ++y, source += 8)
    {
        CtrTexelPair *row = (CtrTexelPair *)texels + kCtrTileRow[y];

        CTR_TILE_PAIR(0, 0)
        CTR_TILE_PAIR(2, 2)
        CTR_TILE_PAIR(4, 8)
        CTR_TILE_PAIR(6, 10)
    }
#undef CTR_TILE_PAIR
    used[0] &= ~1u;
    return changed != 0;
}

#endif
