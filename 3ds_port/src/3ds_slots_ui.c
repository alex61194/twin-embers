/* The save-slot screen on the lower screen's console (the screen's logic is in 3ds_slots_screen.c). */
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>

#include "3ds_log.h"
#include "3ds_slots.h"
#include "3ds_slots_screen.h"
#include "3ds_slots_ui.h"

int CtrSlotsUi_Choose(const char *dir)
{
    static CtrSlotsScreen screen;
    char lines[CTR_SLOTS_ROWS][CTR_SLOTS_COLS + 1];
    int active = CtrSlots_Active(dir);
    bool ask;
    int row;

    hidScanInput();
    ask = (hidKeysHeld() & KEY_L) != 0 || CtrSlots_Existing(dir) >= 2;
    if (!ask)
        return active;
    CtrLog_Write(CTR_LOG_FS, "save slots: screen shown (active %d)", active);
    CtrSlotsScreen_Init(&screen, dir);
    while (!screen.done)
    {
        if (!aptMainLoop())
            exit(0);
        CtrSlotsScreen_Render(&screen, lines);
        consoleClear();
        for (row = 0; row < CTR_SLOTS_ROWS; ++row)
            printf("\x1b[%d;1H%s", row + 1, lines[row]);
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
        hidScanInput();
        {
            u32 down = hidKeysDown();

            if (down & KEY_UP)
                CtrSlotsScreen_Key(&screen, CTR_SLOTS_KEY_UP);
            else if (down & KEY_DOWN)
                CtrSlotsScreen_Key(&screen, CTR_SLOTS_KEY_DOWN);
            else if (down & KEY_A)
                CtrSlotsScreen_Key(&screen, CTR_SLOTS_KEY_A);
            else if (down & KEY_B)
                CtrSlotsScreen_Key(&screen, CTR_SLOTS_KEY_B);
            else if (down & KEY_X)
                CtrSlotsScreen_Key(&screen, CTR_SLOTS_KEY_X);
            else if (down & KEY_Y)
                CtrSlotsScreen_Key(&screen, CTR_SLOTS_KEY_Y);
            else if (down & KEY_START)
                CtrSlotsScreen_Key(&screen, CTR_SLOTS_KEY_START);
            else if (down & KEY_TOUCH)
            {
                touchPosition touch;

                hidTouchRead(&touch);
                CtrSlotsScreen_TapRow(&screen, touch.py / 8);
            }
        }
    }
    CtrSlots_SetActive(dir, screen.chosen);
    CtrLog_Write(CTR_LOG_FS, "save slots: slot %d chosen", screen.chosen);
    consoleClear();
    return screen.chosen;
}
