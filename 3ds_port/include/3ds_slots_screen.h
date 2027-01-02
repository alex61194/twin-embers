#ifndef CTR_SLOTS_SCREEN_H
#define CTR_SLOTS_SCREEN_H

#include <stdbool.h>
#include "3ds_slots.h"

/* The save-slot screen shown before the game starts (hold L while launching, or any start with two or more saves).
 * This file is the screen itself: which slot is picked and what A/X/Y do. It touches no console or input, so a PC test runs
 * it; 3ds_ball_slots_impl.h draws it and 3ds_slots_ui.c puts it on the lower screen. */
typedef enum { CTR_SLOTS_KEY_UP, CTR_SLOTS_KEY_DOWN, CTR_SLOTS_KEY_A, CTR_SLOTS_KEY_B,
               CTR_SLOTS_KEY_X, CTR_SLOTS_KEY_Y, CTR_SLOTS_KEY_START } CtrSlotsKey;

enum { CTR_SLOTS_MODE_LIST, CTR_SLOTS_MODE_COPIES, CTR_SLOTS_MODE_ASK, CTR_SLOTS_MODE_MESSAGE };

typedef struct CtrSlotsScreen {
    const char *dir;
    int mode;                               /* CTR_SLOTS_MODE_* */
    int cursor;                             /* 0..CTR_SLOT_COUNT-1 (list), 0..1 (copies) */
    int lastTap;                            /* the slot a tap picked last, 0 if none */
    bool done;                              /* a slot was chosen to play */
    int chosen;                             /* 1..CTR_SLOT_COUNT once done */
    CtrSlotInfo slot[CTR_SLOT_COUNT];
    CtrSlotInfo copy[2];                    /* .bak and .bak.prev of the highlighted slot */
    int copyChoice;                         /* the copy being asked about, 0 or 1 */
    char message[2][96];
} CtrSlotsScreen;

void CtrSlotsScreen_Init(CtrSlotsScreen *s, const char *dir);
void CtrSlotsScreen_Key(CtrSlotsScreen *s, CtrSlotsKey key);
/* A tap on slot 0..CTR_SLOT_COUNT-1 picks it, a second tap plays it; among the copies, a tap on a usable one asks about it. */
void CtrSlotsScreen_Tap(CtrSlotsScreen *s, int row);

#endif
