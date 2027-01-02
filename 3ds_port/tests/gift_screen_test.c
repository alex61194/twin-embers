/* 3ds_gift_screen.c with a stand-in relay and game: the wait, the list, taking a gift once, the ledger across a restart, and the failures. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "3ds_gift_screen.h"

static uint8_t sList[1 + 5 * CTR_GIFT_BYTES];
static int sAnswer, sStartOk = 1, sGive = CTR_GIVE_BAG, sGiven, sCancelled;
static uint32_t sCounter = 3;

bool CtrGiftNet_Start(uint8_t language) { (void)language; return sStartOk != 0; }
int CtrGiftNet_Poll(uint8_t *body, size_t size, size_t *len)
{
    if (sAnswer == CTR_GIFT_NET_LIST) {
        assert(size >= sizeof(sList));
        memcpy(body, sList, sizeof(sList));
        *len = sizeof(sList);
    }
    return sAnswer;
}
void CtrGiftNet_Cancel(void) { ++sCancelled; }
bool CtrGiftGame_Info(uint32_t *trainerId, uint32_t *saveCounter) { *trainerId = 0xABCD1234; *saveCounter = sCounter; return true; }
int CtrGiftGame_Give(const CtrGift *gift) { (void)gift; if (sGive <= CTR_GIVE_BAG) ++sGiven; return sGive; }

static void Tap(int hit)
{
    CtrGiftScreen_Touch(1, 1, hit);
    CtrGiftScreen_Touch(0, 0, -1);
}

static CtrPokeTouchGift View(void)
{
    CtrPokeTouchGift v;
    char bar[3][PT_BAR_LEN];

    CtrGiftScreen_Fill(&v, bar);
    return v;
}

static void Open(void)
{
    CtrGiftScreen_Open();
    CtrGiftScreen_Tick();
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    CtrGiftScreen_SetDir(argv[1]);
    sList[0] = 5;
    for (int i = 0; i < 5; ++i) {
        uint8_t *g = sList + 1 + i * CTR_GIFT_BYTES;
        g[0] = (uint8_t)(i + 1); g[2] = CTR_GIFT_ITEM; g[4] = 4; g[6] = 1;
        snprintf((char *)g + 12, CTR_GIFT_TITLE, "Gift %d", i + 1);
    }

    sStartOk = 0; CtrGiftScreen_Open();
    assert(View().state == PT_GIFT_MESSAGE); Tap(PT_GIFT_HIT_OK); assert(!CtrGiftScreen_On());
    sStartOk = 1;
    for (int err = CTR_GIFT_NET_NO_ANSWER; err <= CTR_GIFT_NET_NO_SERVER; ++err) {
        sAnswer = err; Open();
        assert(View().state == PT_GIFT_MESSAGE); Tap(PT_GIFT_HIT_OK); assert(!CtrGiftScreen_On());
    }
    sAnswer = CTR_GIFT_NET_WAIT; Open();
    assert(View().state == PT_GIFT_WAIT); Tap(PT_GIFT_HIT_CANCEL); assert(!CtrGiftScreen_On() && sCancelled == 1);

    sAnswer = CTR_GIFT_NET_LIST; Open();
    assert(View().state == PT_GIFT_LIST && View().count == 4 && View().pages == 2 && View().canTake);
    CtrGiftScreen_Touch(1, 1, PT_GIFT_HIT_TAKE); CtrGiftScreen_Touch(0, 1, -1); CtrGiftScreen_Touch(0, 0, -1);   /* slid off: nothing */
    assert(!sGiven);
    Tap(PT_GIFT_HIT_TAKE);
    assert(sGiven == 1 && View().state == PT_GIFT_MESSAGE);
    Tap(PT_GIFT_HIT_OK);
    assert(View().state == PT_GIFT_LIST && View().taken[0] && !View().canTake);
    Tap(PT_GIFT_HIT_TAKE); assert(sGiven == 1);                                   /* once */
    Tap(PT_GIFT_HIT_MORE); assert(View().page == 1 && View().count == 1);
    Tap(PT_GIFT_HIT_CARD + 2); assert(View().sel == 0);                           /* no third card on the last page */
    Tap(PT_GIFT_HIT_MORE); assert(View().page == 0);
    Tap(PT_GIFT_HIT_CARD + 1); sGive = CTR_GIVE_BAG_FULL; Tap(PT_GIFT_HIT_TAKE); Tap(PT_GIFT_HIT_OK);
    assert(!View().taken[1] && View().canTake);                                   /* a full Bag does not use the gift up */
    Tap(PT_GIFT_HIT_BACK); assert(!CtrGiftScreen_On());

    sCounter = 4; Open();                                                         /* saved after: still taken */
    assert(View().taken[0] && !View().taken[1]);
    CtrGiftScreen_Close();
    puts("gift_screen_test ok");
    return 0;
}
