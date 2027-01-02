#ifndef FIRERED_3DS_BOX_SORT_H
#define FIRERED_3DS_BOX_SORT_H

#include <stdint.h>

/* SORT for the PC's boxes (the Extras page of OPTIONS): the order in which the thirty places of one box are to be refilled. Only the order is
 * worked out here, from a small key per place; the game moves the Pokemon (pokemon_storage_system_data.c, CtrBox_Sort) and checks that not one was
 * lost or repeated. The order is always a permutation of 0..count-1 and stable: places that compare equal keep their places. */
enum { CTR_BOXSORT_NAME = 0, CTR_BOXSORT_NUMBER, CTR_BOXSORT_LEVEL, CTR_BOXSORT_TYPE, CTR_BOXSORT_MODES };
#define CTR_BOXSORT_MAX 30
#define CTR_BOXSORT_NAME_LEN 11

typedef struct {
    uint8_t empty;                          /* no Pokemon there: always last */
    uint16_t dex;                           /* National Pokedex number, 0xFFFF for an egg */
    uint8_t level;
    uint8_t type1, type2;                   /* 0xFF for an egg */
    uint8_t name[CTR_BOXSORT_NAME_LEN];     /* the species' name in the game's own codes, 0xFF ended */
} CtrBoxSortKey;

/* order[i] is the place whose Pokemon goes to place i. Returns 1, or 0 for a count out of range (nothing written). */
int CtrBoxSort_Order(const CtrBoxSortKey *keys, int count, int mode, uint8_t *order);

#endif
