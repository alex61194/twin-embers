#ifndef FIRERED_3DS_STREET_LAMPS_H
#define FIRERED_3DS_STREET_LAMPS_H

#include <stdint.h>

/*
 * The street lamps of seven cities of Kanto. FireRed's maps have no lamp of any kind, so these are the port's own:
 * drawn by the compositor (3ds_street_lamps_impl.h) over the map, with the DAY/NIGHT option on, and lit with the windows
 * (CtrDayNight_Lights). They stand on open ground, never on a fence or in front of one, and are solid while they are
 * shown (CtrStreetLamps_Blocks, asked by the game's MapGridGetCollisionAt: recipe 0405); the map and the save are not
 * touched. A place is a metatile that can go solid without closing any way: tools/test_street_lamps.py checks each of
 * them against the game's maps, and that all of the city can still be reached. Coordinates are the map's own.
 */
typedef struct
{
    uint8_t x, y;
} CtrStreetLamp;

static const CtrStreetLamp kCtrLamps_ViridianCity[] = {
    {23, 4}, {23, 14}, {29, 19}, {38, 18}, {19, 20}, {33, 23}, {38, 23}, {23, 26}, {29, 26}, {19, 29},
};
static const CtrStreetLamp kCtrLamps_PewterCity[] = {
    {25, 10}, {25, 15}, {36, 15}, {36, 18}, {25, 22}, {36, 22}, {12, 25}, {7, 29}, {20, 33}, {24, 33},
};
static const CtrStreetLamp kCtrLamps_CeruleanCity[] = {
    {26, 10}, {38, 13}, {26, 16}, {11, 21}, {7, 22}, {16, 24}, {36, 24}, {16, 35}, {30, 35},
};
static const CtrStreetLamp kCtrLamps_VermilionCity[] = {
    {23, 9}, {31, 9}, {39, 9}, {23, 14}, {39, 15}, {24, 19}, {12, 20}, {18, 20}, {31, 20}, {34, 22}, {38, 22},
};
static const CtrStreetLamp kCtrLamps_CeladonCity[] = {
    {4, 14}, {8, 15}, {22, 16}, {35, 16}, {43, 16}, {51, 16}, {41, 21}, {43, 21}, {10, 22}, {16, 22}, {24, 27},
    {31, 28}, {24, 31},
};
static const CtrStreetLamp kCtrLamps_FuchsiaCity[] = {
    {30, 8}, {21, 10}, {5, 13}, {43, 17}, {3, 23}, {44, 25}, {29, 29}, {3, 30}, {29, 33}, {44, 34},
};
static const CtrStreetLamp kCtrLamps_SaffronCity[] = {
    {31, 12}, {36, 12}, {16, 17}, {51, 17}, {16, 24}, {51, 24}, {16, 33}, {31, 33}, {35, 33}, {51, 33}, {16, 40},
    {51, 40}, {32, 42}, {37, 42},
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
 * The lamp, a wrought iron lantern of 14x33: its foot a pixel above the bottom of its metatile, its head (CTR_LAMP_HEAD
 * rows) above that metatile. 'O' the outline, 'd' 'm' 'l' the iron from dark to light, 'w' 'y' 'a' the glass from its
 * middle out, '.' clear.
 */
#define CTR_LAMP_WIDTH 14
#define CTR_LAMP_HEIGHT 33
#define CTR_LAMP_HEAD (CTR_LAMP_HEIGHT - 15)
/* The middle of the glass, from the top. */
#define CTR_LAMP_LIGHT 9
static const char kCtrLampArt[CTR_LAMP_HEIGHT][CTR_LAMP_WIDTH + 1] = {
    "......OO......",
    ".....OldO.....",
    "......OO......",
    "....OOllOO....",
    "...OlmmmddO...",
    "..OlmmmmmddO..",
    ".OOOOOOOOOOOO.",
    "..OywwddwyaO..",
    "..OywwddwyaO..",
    "..OywwddwyaO..",
    "..OyywddyyaO..",
    "...OywddyaO...",
    "...OyyddaaO...",
    "...OOOOOOOO...",
    "....OlmddO....",
    ".....OldO.....",
    ".....OldO.....",
    ".....OldO.....",
    ".....OldO.....",
    "....OlmddO....",
    ".....OldO.....",
    ".....OldO.....",
    ".....OldO.....",
    ".....OldO.....",
    ".....OldO.....",
    ".....OldO.....",
    ".....OldO.....",
    ".....OldO.....",
    "....OlmddO....",
    "....OlmddO....",
    "...OlmmdddO...",
    "..OlmmmmdddO..",
    "..OOOOOOOOOO..",
};

/* A pixel of the lamp as 0xRRGGBBAA, its glass unlit; 0 where it is clear. */
static inline uint32_t CtrStreetLamp_Pixel(unsigned x, unsigned y)
{
    switch (kCtrLampArt[y][x])
    {
    case 'O': return 0x282c40ffu;
    case 'd': return 0x424a6bffu;
    case 'm': return 0x636b8cffu;
    case 'l': return 0x9ca8c4ffu;
    case 'w': return 0xeef6faffu;
    case 'y': return 0xd6e4eeffu;
    case 'a': return 0xb2c4d6ffu;
    default: return 0;
    }
}

/* The glass lit, 0 for everything else. */
static inline uint32_t CtrStreetLamp_Glass(unsigned x, unsigned y)
{
    switch (kCtrLampArt[y][x])
    {
    case 'w': return 0xfffcdeffu;
    case 'y': return 0xffe28cffu;
    case 'a': return 0xf7b252ffu;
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
