#ifndef CTR_ACHIEVEMENTS_H
#define CTR_ACHIEVEMENTS_H

#include <stdint.h>

/* ACHIEVEMENTS (HOME's panel, with the statistics): a goal is a number the game already counts reaching a threshold. Nothing is stored
 * but the bits of the ones reached (CtrSettings_Achievements, in the console's settings, not in a save). The names are the renderer's
 * (3ds_poketouch.c keeps them in the same order). */
enum { CTR_ACHV_STEPS, CTR_ACHV_BATTLES, CTR_ACHV_TRAINERS, CTR_ACHV_CAUGHT, CTR_ACHV_CENTERS, CTR_ACHV_MINUTES, CTR_ACHV_BADGES,
       CTR_ACHV_SEEN, CTR_ACHV_DEX, CTR_ACHV_VALUES };
#define CTR_ACHV_COUNT 18
#define CTR_ACHV_PER_PAGE 6

typedef struct {
    uint8_t value;                  /* CTR_ACHV_*: which number */
    uint32_t goal;                  /* reached at or above this */
} CtrAchvGoal;

static const CtrAchvGoal kCtrAchv[CTR_ACHV_COUNT] = {
    {CTR_ACHV_STEPS, 10000},   {CTR_ACHV_STEPS, 100000}, {CTR_ACHV_BATTLES, 100},  {CTR_ACHV_BATTLES, 500},  {CTR_ACHV_TRAINERS, 50},
    {CTR_ACHV_TRAINERS, 150},  {CTR_ACHV_CAUGHT, 10},    {CTR_ACHV_CAUGHT, 50},    {CTR_ACHV_CAUGHT, 100},   {CTR_ACHV_SEEN, 50},
    {CTR_ACHV_SEEN, 100},      {CTR_ACHV_DEX, 151},      {CTR_ACHV_BADGES, 1},     {CTR_ACHV_BADGES, 4},     {CTR_ACHV_BADGES, 8},
    {CTR_ACHV_CENTERS, 25},    {CTR_ACHV_MINUTES, 600},  {CTR_ACHV_MINUTES, 3000},
};

/* The bits of every goal the numbers reach. */
static inline uint32_t CtrAchv_Reached(const uint32_t values[CTR_ACHV_VALUES])
{
    uint32_t mask = 0;

    for (int i = 0; i < CTR_ACHV_COUNT; ++i)
        if (values[kCtrAchv[i].value] >= kCtrAchv[i].goal)
            mask |= 1u << i;
    return mask;
}

static inline int CtrAchv_Count(uint32_t mask)
{
    int n = 0;

    for (int i = 0; i < CTR_ACHV_COUNT; ++i)
        n += (int)(mask >> i & 1u);
    return n;
}

#endif
