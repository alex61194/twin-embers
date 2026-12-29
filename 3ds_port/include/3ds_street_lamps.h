#ifndef FIRERED_3DS_STREET_LAMPS_H
#define FIRERED_3DS_STREET_LAMPS_H

#include <stdint.h>

/*
 * The street lamps of the seven cities of Kanto with fences. FireRed's maps have no lamp of any kind, so these
 * are the port's own: drawn by the compositor (3ds_street_lamps_impl.h) over the map, with the DAY/NIGHT option
 * on, and lit with the windows (CtrDayNight_Lights). The map itself is not touched: a lamp stands on a tile of a
 * fence, which nobody could walk on before either, so no path changes. Each place is a metatile that is solid
 * and drawn under the people (METATILE_LAYER_TYPE_COVERED): tools/test_street_lamps.py checks every one of them
 * against the game's maps. Coordinates are the map's own, in metatiles.
 */
typedef struct
{
    uint8_t x, y;
} CtrStreetLamp;

static const CtrStreetLamp kCtrLamps_ViridianCity[] = {
    {18, 6}, {11, 16}, {18, 16}, {30, 15}, {40, 15},
};
static const CtrStreetLamp kCtrLamps_PewterCity[] = {
    {6, 6}, {25, 6}, {31, 6}, {11, 14}, {19, 14}, {8, 20}, {14, 20}, {20, 20}, {27, 25}, {36, 25}, {26, 30}, {36, 30},
};
static const CtrStreetLamp kCtrLamps_CeruleanCity[] = {
    {9, 5}, {19, 5}, {31, 4}, {38, 4}, {41, 17}, {1, 19}, {7, 19}, {38, 20}, {41, 20}, {17, 32}, {25, 32}, {38, 32},
    {19, 35}, {28, 35},
};
static const CtrStreetLamp kCtrLamps_VermilionCity[] = {
    {30, 6}, {35, 6}, {40, 6}, {43, 17}, {9, 24}, {18, 24},
};
static const CtrStreetLamp kCtrLamps_CeladonCity[] = {
    {23, 17}, {30, 17}, {31, 23}, {36, 23}, {40, 23}, {44, 23}, {51, 23},
};
static const CtrStreetLamp kCtrLamps_FuchsiaCity[] = {
    {21, 7}, {28, 7}, {6, 17}, {30, 18}, {32, 19}, {38, 19}, {45, 19}, {18, 22}, {23, 22}, {32, 23}, {31, 33}, {35, 33},
    {39, 33}, {42, 33},
};
static const CtrStreetLamp kCtrLamps_SaffronCity[] = {
    {18, 9}, {24, 9}, {30, 9}, {30, 14}, {33, 14}, {37, 14}, {41, 14}, {44, 14}, {51, 14}, {9, 24}, {54, 24}, {13, 29},
    {54, 29}, {20, 31}, {28, 31}, {38, 31}, {47, 31}, {17, 43}, {52, 43},
};

/*
 * The two beacons of Vermilion's harbour are the map's own; they get a lamp's light around them, and
 * their domes (kCtrBeaconTiles, the left half; the right is its mirror) are drawn lit over it. A place is the metatile right of the beacon's
 * middle, below its dome.
 */
static const CtrStreetLamp kCtrBeacons_VermilionCity[] = {
    {21, 33}, {26, 33},
};
static const uint16_t kCtrBeaconTiles[2] = {700, 716};

/*
 * The lamp, 8x22: its foot a pixel above the bottom of its metatile, its head (CTR_LAMP_HEAD rows) in the metatile
 * above. A colour index a pixel, '.' for none, 'g' for the glass. The colours are the ones FireRed gives its fences
 * and Vermilion's beacons (the General tileset's palette 3), and a pale glass.
 */
#define CTR_LAMP_WIDTH 8
#define CTR_LAMP_HEIGHT 22
#define CTR_LAMP_HEAD 7
static const char kCtrLampArt[CTR_LAMP_HEIGHT][CTR_LAMP_WIDTH + 1] = {
    "...77...",
    "..7117..",
    ".712237.",
    "7gggggg7",
    "7gggggg7",
    "7gggggg7",
    ".7gggg7.",
    ".733447.",
    "..7247..",
    "..7247..",
    "..7247..",
    "..7247..",
    "..7247..",
    "..7247..",
    "..7247..",
    "..7247..",
    "..7247..",
    "..7247..",
    "..7247..",
    ".712347.",
    ".723347.",
    ".777777.",
};

/* A pixel of the lamp as 0xRRGGBBAA, 0 where it is clear. */
static inline uint32_t CtrStreetLamp_Pixel(unsigned x, unsigned y)
{
    switch (kCtrLampArt[y][x])
    {
    case '1': return 0xf6f6ffffu;
    case '2': return 0xcddeeeffu;
    case '3': return 0xacbdcdffu;
    case '4': return 0x94a4b4ffu;
    case '7': return 0x414a6affu;
    case 'g': return 0xf6f6deffu;
    default: return 0;
    }
}

/* The pixel nearest an estimate that is a multiple of 16 from a layer's scroll: metatiles stand on it whatever frame
 * the estimate is from (it is a few pixels old while the camera moves). */
static inline int CtrStreetLamp_Snap(int estimate, unsigned scroll)
{
    int off = (int)(((unsigned)estimate + scroll) & 15u);

    return estimate + (off < 8 ? -off : 16 - off);
}

#endif
