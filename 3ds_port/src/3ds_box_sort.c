#include "3ds_box_sort.h"

/* The game's text codes: capital A..Z are 0xBB..0xD4 and small a..z 0xD5..0xEE, so folding a small letter to its capital takes 26 off it.
 * The end code 0xFF comes before any letter, so a name comes before the longer names it begins. */
static int Fold(uint8_t c)
{
    if (c == 0xFF)
        return 0;
    return c >= 0xD5 && c <= 0xEE ? c - 26 : c;
}

static int NameCompare(const uint8_t *a, const uint8_t *b)
{
    for (int i = 0; i < CTR_BOXSORT_NAME_LEN; ++i) {
        int x = Fold(a[i]), y = Fold(b[i]);

        if (x != y)
            return x < y ? -1 : 1;
        if (a[i] == 0xFF)
            break;
    }
    return 0;
}

static int Cmp(int x, int y)
{
    return x < y ? -1 : x > y ? 1 : 0;
}

/* a before b: negative; after: positive; same: 0. */
static int Compare(const CtrBoxSortKey *a, const CtrBoxSortKey *b, int mode)
{
    int c = 0;

    if (a->empty || b->empty)
        return Cmp(a->empty, b->empty);
    switch (mode) {
    case CTR_BOXSORT_NAME:
        c = NameCompare(a->name, b->name);
        break;
    case CTR_BOXSORT_LEVEL:
        c = Cmp(b->level, a->level);                        /* the highest first */
        break;
    case CTR_BOXSORT_TYPE:
        c = Cmp(a->type1, b->type1);
        if (!c)
            c = Cmp(a->type2, b->type2);
        break;
    default:
        break;
    }
    return c ? c : Cmp(a->dex, b->dex);
}

int CtrBoxSort_Order(const CtrBoxSortKey *keys, int count, int mode, uint8_t *order)
{
    if (!keys || !order || count < 0 || count > CTR_BOXSORT_MAX || mode < 0 || mode >= CTR_BOXSORT_MODES)
        return 0;
    for (int i = 0; i < count; ++i)
        order[i] = (uint8_t)i;
    for (int i = 1; i < count; ++i) {                       /* insertion: stable */
        uint8_t v = order[i];
        int j = i;

        while (j > 0 && Compare(&keys[v], &keys[order[j - 1]], mode) < 0) {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = v;
    }
    return 1;
}
