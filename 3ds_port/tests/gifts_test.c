/* Host test of 3ds_gifts.c: the GIFT_LIST read, its checks, and the ledger (hand-made cases). */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "3ds_gifts.h"

static void Put(uint8_t *g, unsigned id, unsigned kind, unsigned flags, unsigned value, unsigned amount, unsigned held, const char *title)
{
    memset(g, 0, CTR_GIFT_BYTES);
    g[0] = id & 255; g[1] = id >> 8; g[2] = kind; g[3] = flags; g[4] = value & 255; g[5] = value >> 8; g[6] = amount;
    g[8] = held & 255; g[9] = held >> 8;
    strncpy((char *)g + 12, title, CTR_GIFT_TITLE - 1);
}

int main(void)
{
    uint8_t body[1 + 6 * CTR_GIFT_BYTES];
    CtrGift out[CTR_GIFT_MAX];
    CtrGiftLedger l;
    char text[512];

    assert(CtrGift_ValidSpecies(1) && CtrGift_ValidSpecies(251) && !CtrGift_ValidSpecies(252) && !CtrGift_ValidSpecies(276) &&
           CtrGift_ValidSpecies(277) && CtrGift_ValidSpecies(411) && !CtrGift_ValidSpecies(412) && !CtrGift_ValidSpecies(0));
    assert(CtrGift_ValidItem(1) && CtrGift_ValidItem(374) && !CtrGift_ValidItem(375) && !CtrGift_ValidItem(0));

    body[0] = 6;
    Put(body + 1, 1, CTR_GIFT_ITEM, 0, 13, 5, 0, "Potions");
    Put(body + 1 + 48, 2, CTR_GIFT_POKEMON, CTR_GIFT_SHINY, 25, 5, 0, "Pikachu\x01\x1f!");   /* control bytes are made spaces */
    Put(body + 1 + 96, 3, CTR_GIFT_POKEMON, 0, 260, 5, 0, "Unused slot");                   /* skipped */
    Put(body + 1 + 144, 4, CTR_GIFT_ITEM, 0, 13, 100, 0, "Too many");                       /* skipped */
    Put(body + 1 + 192, 5, CTR_GIFT_ITEM, 0, 13, 1, 0, "");                                 /* skipped: no name */
    Put(body + 1 + 240, 6, CTR_GIFT_POKEMON, 0, 150, 70, 375, "Bad held item");             /* skipped */
    assert(CtrGift_Decode(body, sizeof(body), out) == 2);
    assert(out[0].id == 1 && out[0].kind == CTR_GIFT_ITEM && out[0].value == 13 && out[0].amount == 5 && !strcmp(out[0].title, "Potions"));
    assert(out[1].id == 2 && (out[1].flags & CTR_GIFT_SHINY) && !strcmp(out[1].title, "Pikachu  !"));
    assert(CtrGift_Decode(body, sizeof(body) - 1, out) == 0);      /* the length must be exactly the count's */
    body[0] = 9;
    assert(CtrGift_Decode(body, sizeof(body), out) == 0);          /* more than CTR_GIFT_MAX */
    assert(CtrGift_Decode(body, 0, out) == 0);

    memset(&l, 0, sizeof(l));
    assert(!CtrGift_Taken(&l, 7, 3));
    CtrGift_MarkTaken(&l, 7, 3); CtrGift_MarkTaken(&l, 7, 3); CtrGift_MarkTaken(&l, 12, 3); CtrGift_MarkTaken(&l, 0, 3);
    assert(l.count == 2 && CtrGift_Taken(&l, 7, 3) && CtrGift_Taken(&l, 12, 3));      /* taken for the rest of this run */
    assert(CtrGift_LedgerFormat(&l, text, sizeof(text)) == strlen("gifts=7:3,12:3\n") && !strcmp(text, "gifts=7:3,12:3\n"));
    { char tiny[6]; assert(CtrGift_LedgerFormat(&l, tiny, sizeof(tiny)) == 0); }     /* too small */
    CtrGift_LedgerParse(&l, text);                                                    /* a restart */
    assert(!CtrGift_Taken(&l, 7, 3));                                                 /* nothing was saved: offered again */
    assert(CtrGift_Taken(&l, 7, 4));                                                  /* the save was written after it: taken */
    CtrGift_LedgerParse(&l, "cheat0=1\ngifts=3:1,4:2,x\nother=2\n");
    assert(l.count == 2 && CtrGift_Taken(&l, 3, 9) && CtrGift_Taken(&l, 4, 9));
    CtrGift_LedgerParse(&l, "nothing here");
    assert(l.count == 0);
    for (unsigned i = 1; i <= CTR_GIFT_LEDGER_MAX + 5; ++i)                            /* the oldest are forgotten */
        CtrGift_MarkTaken(&l, (uint16_t)i, 1);
    assert(l.count == CTR_GIFT_LEDGER_MAX && !CtrGift_Taken(&l, 1, 1) && CtrGift_Taken(&l, CTR_GIFT_LEDGER_MAX + 5, 1));

    puts("gifts_test ok");
    return 0;
}
