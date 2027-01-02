#ifndef CTR_GIFT_SCREEN_H
#define CTR_GIFT_SCREEN_H

/*
 * OPTIONS' Mystery Gift screen: what it shows and what its touches do. It asks the relay for the list (3ds_gift_net.c), shows the gifts with
 * NEW or TAKEN, hands the chosen one to the game (3ds_gifts_game.c) and writes the ledger (3ds_gifts.c). The drawing is in 3ds_gift_draw_impl.h.
 * The two sides it needs are declared below, so a computer test gives its own.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "3ds_gifts.h"
#include "3ds_poketouch.h"

/* The network side: start a request (false: one is still running, or there is no relay), then poll: 0 still waiting, 1 the GIFT_LIST body is
 * in `body` (its length in *len), CTR_GIFT_NET_* an error. */
enum { CTR_GIFT_NET_WAIT = 0, CTR_GIFT_NET_LIST = 1, CTR_GIFT_NET_NO_SERVER = -1, CTR_GIFT_NET_NO_ANSWER = -2 };
bool CtrGiftNet_Start(uint8_t language);
int CtrGiftNet_Poll(uint8_t *body, size_t size, size_t *len);
void CtrGiftNet_Cancel(void);

/* The game side: which save is loaded (false: no game to give to), and hand a gift over. */
enum { CTR_GIVE_PARTY, CTR_GIVE_PC, CTR_GIVE_BAG, CTR_GIVE_BAG_FULL, CTR_GIVE_BOX_FULL, CTR_GIVE_BUSY, CTR_GIVE_TOO_SOON, CTR_GIVE_REFUSED };
bool CtrGiftGame_Info(uint32_t *trainerId, uint32_t *saveCounter);
int CtrGiftGame_Give(const CtrGift *gift);

void CtrGiftScreen_Open(void);
bool CtrGiftScreen_On(void);
void CtrGiftScreen_Close(void);
/* A frame: the network's answer taken. Then a touch (phase and CtrPokeTouch_GiftHit's code under it, -1 for none): acts on release. */
void CtrGiftScreen_Tick(void);
void CtrGiftScreen_Touch(int touchDown, int touchActive, int hit);
void CtrGiftScreen_Fill(CtrPokeTouchGift *view, char bar[3][PT_BAR_LEN]);
/* The directory the ledger files go in (default sdmc:/3ds/twinembers). */
void CtrGiftScreen_SetDir(const char *dir);

#endif
