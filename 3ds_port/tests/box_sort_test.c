#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "3ds_box_sort.h"

static CtrBoxSortKey Key(int empty, unsigned dex, int level, int t1, int t2, const char *name)
{
    CtrBoxSortKey k;

    memset(&k, 0xFF, sizeof(k));
    k.empty = (uint8_t)empty;
    k.dex = (uint16_t)dex;
    k.level = (uint8_t)level;
    k.type1 = (uint8_t)t1;
    k.type2 = (uint8_t)t2;
    memset(k.name, 0xFF, sizeof(k.name));
    for (int i = 0; name[i] && i < CTR_BOXSORT_NAME_LEN - 1; ++i)
        k.name[i] = name[i] >= 'a' ? (uint8_t)(0xD5 + name[i] - 'a') : (uint8_t)(0xBB + name[i] - 'A');
    return k;
}

static void CheckPermutation(const uint8_t *o, int n)
{
    int seen[CTR_BOXSORT_MAX] = {0};

    for (int i = 0; i < n; ++i) {
        assert(o[i] < n && !seen[o[i]]);
        seen[o[i]] = 1;
    }
}

int main(void)
{
    CtrBoxSortKey k[CTR_BOXSORT_MAX];
    uint8_t o[CTR_BOXSORT_MAX];

    k[0] = Key(0, 25, 12, 13, 13, "Pikachu");
    k[1] = Key(1, 0, 0, 0, 0, "");
    k[2] = Key(0, 1, 30, 12, 3, "Bulbasaur");
    k[3] = Key(0, 4, 8, 10, 10, "Charmander");
    k[4] = Key(0, 0xFFFF, 5, 0xFF, 0xFF, "EGG");
    k[5] = Key(0, 7, 8, 11, 11, "squirtle");            /* small letters fold to capitals */
    k[6] = Key(0, 25, 40, 13, 13, "Pikachu");           /* same as place 0 but a higher level */
    k[7] = Key(0, 6, 36, 10, 2, "Charizard");
    for (int m = 0; m < CTR_BOXSORT_MODES; ++m) {
        assert(CtrBoxSort_Order(k, 8, m, o));
        CheckPermutation(o, 8);
        assert(o[7] == 1 || k[o[7]].empty);             /* the empty place is last */
        assert(k[o[7]].empty);
        assert(!k[o[6]].empty);
    }
    CtrBoxSort_Order(k, 8, CTR_BOXSORT_NAME, o);
    assert(o[0] == 2 && o[1] == 7 && o[2] == 3);        /* Bulbasaur, Charizard, Charmander */
    assert(o[3] == 4);                                  /* EGG */
    assert(o[4] == 0 && o[5] == 6 && o[6] == 5);        /* Pikachu, Pikachu (the order kept), squirtle */
    CtrBoxSort_Order(k, 8, CTR_BOXSORT_NUMBER, o);
    assert(o[0] == 2 && o[1] == 3 && o[2] == 7 && o[3] == 5 && o[6] == 4);   /* eggs after every number */
    CtrBoxSort_Order(k, 8, CTR_BOXSORT_LEVEL, o);
    assert(o[0] == 6 && o[1] == 7 && o[2] == 2);        /* 40, 36, 30 */
    CtrBoxSort_Order(k, 8, CTR_BOXSORT_TYPE, o);
    assert(o[0] == 7 && o[1] == 3 && o[2] == 5);        /* types 10/2, 10/10, 11 */
    assert(o[6] == 4);                                  /* the egg after every type */
    /* A prefix goes before the longer name. */
    k[0] = Key(0, 1, 1, 0, 0, "Mew");
    k[1] = Key(0, 2, 1, 0, 0, "Mewtwo");
    CtrBoxSort_Order(k, 2, CTR_BOXSORT_NAME, o);
    assert(o[0] == 0);
    k[0] = Key(0, 2, 1, 0, 0, "Mewtwo");
    k[1] = Key(0, 1, 1, 0, 0, "Mew");
    CtrBoxSort_Order(k, 2, CTR_BOXSORT_NAME, o);
    assert(o[0] == 1);
    /* A full box of pseudo-random places, every mode: always a permutation, and the same input gives the same order. */
    unsigned s = 12345;
    for (int round = 0; round < 200; ++round) {
        uint8_t again[CTR_BOXSORT_MAX];

        for (int i = 0; i < CTR_BOXSORT_MAX; ++i) {
            char nm[8];

            s = s * 1103515245u + 12345u;
            snprintf(nm, sizeof(nm), "%c%c", 'A' + (s >> 16) % 26, 'a' + (s >> 20) % 26);
            k[i] = Key((s >> 9) % 5 == 0, (s >> 3) % 40, 1 + (s >> 12) % 100, (s >> 5) % 17, (s >> 7) % 17, nm);
        }
        for (int m = 0; m < CTR_BOXSORT_MODES; ++m) {
            assert(CtrBoxSort_Order(k, CTR_BOXSORT_MAX, m, o) && CtrBoxSort_Order(k, CTR_BOXSORT_MAX, m, again));
            CheckPermutation(o, CTR_BOXSORT_MAX);
            assert(!memcmp(o, again, sizeof(o)));
            int empties = 0;

            for (int i = 0; i < CTR_BOXSORT_MAX; ++i) {
                if (k[o[i]].empty)
                    empties++;
                else
                    assert(!empties);                   /* no Pokemon after an empty place */
            }
        }
    }
    assert(!CtrBoxSort_Order(k, 31, 0, o) && !CtrBoxSort_Order(k, 5, 4, o) && !CtrBoxSort_Order(k, -1, 0, o));
    puts("PASS box sort: permutation, stability, empties last, four orders");
    return 0;
}
