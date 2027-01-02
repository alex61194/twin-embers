#ifndef CTR_SLOTS_SCREEN_H
#define CTR_SLOTS_SCREEN_H

#include <stdbool.h>
#include "3ds_slots.h"

/* The save-slot screen shown before the game starts (hold L while launching, or any start with two or more saves).
 * This file is the screen itself: which slot is picked, what A/X/Y do, and the 40x30 text it shows. It touches no
 * console or input, so a PC test runs it; 3ds_slots_ui.c puts it on the lower screen. */
#define CTR_SLOTS_COLS 40
#define CTR_SLOTS_ROWS 30
#define CTR_SLOTS_FIRST_ROW 4               /* the row of slot 1 on screen: a tap on row r picks slot r - FIRST_ROW + 1 */

typedef enum { CTR_SLOTS_KEY_UP, CTR_SLOTS_KEY_DOWN, CTR_SLOTS_KEY_A, CTR_SLOTS_KEY_B,
               CTR_SLOTS_KEY_X, CTR_SLOTS_KEY_Y, CTR_SLOTS_KEY_START } CtrSlotsKey;

typedef struct {
    const char *dir;
    int mode;                               /* list, choosing a copy, asking, or a message */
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
/* A tap on a text row: picks that slot, a second tap on it plays it. */
void CtrSlotsScreen_TapRow(CtrSlotsScreen *s, int row);
void CtrSlotsScreen_Render(const CtrSlotsScreen *s, char lines[CTR_SLOTS_ROWS][CTR_SLOTS_COLS + 1]);

/* True once any line had to be cut to the screen's width (for tests). */
bool CtrSlotsScreen_Overflowed(void);

#endif
