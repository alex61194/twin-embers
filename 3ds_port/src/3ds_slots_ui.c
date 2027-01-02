/* The save-slot screen's loop on the lower screen (its logic is in 3ds_slots_screen.c, its drawing in 3ds_ball_slots_impl.h). */
#include <3ds.h>
#include <stdlib.h>

#include "3ds_bottom.h"
#include "3ds_log.h"
#include "3ds_poketouch.h"
#include "3ds_slots.h"
#include "3ds_slots_screen.h"
#include "3ds_slots_ui.h"

int CtrSlotsUi_Choose(const char *dir)
{
    static CtrSlotsScreen screen;
    static const struct { u32 key; CtrSlotsKey means; } kKeys[] = {
        {KEY_UP, CTR_SLOTS_KEY_UP}, {KEY_DOWN, CTR_SLOTS_KEY_DOWN}, {KEY_A, CTR_SLOTS_KEY_A}, {KEY_B, CTR_SLOTS_KEY_B},
        {KEY_X, CTR_SLOTS_KEY_X}, {KEY_Y, CTR_SLOTS_KEY_Y}, {KEY_START, CTR_SLOTS_KEY_START}};
    int active = CtrSlots_Active(dir);
    uint16_t *canvas;
    bool ask, draw = true;

    hidScanInput();
    ask = (hidKeysHeld() & KEY_L) != 0 || CtrSlots_Existing(dir) >= 2;
    if (!ask)
        return active;
    canvas = malloc(CTR_BOTTOM_WIDTH * CTR_BOTTOM_HEIGHT * sizeof(*canvas));
    if (canvas == NULL)
    {
        CtrLog_Write(CTR_LOG_FS, "save slots: no memory for the screen, slot %d kept", active);
        return active;
    }
    CtrLog_Write(CTR_LOG_FS, "save slots: screen shown (active %d)", active);
    CtrSlotsScreen_Init(&screen, dir);
    while (!screen.done)
    {
        u32 down;

        if (!aptMainLoop())
            exit(0);
        if (draw)
        {
            CtrPokeTouch_SlotsDraw(canvas, &screen);
            CtrBottom_BlitRect(canvas, 0, 0, CTR_BOTTOM_WIDTH, CTR_BOTTOM_HEIGHT);
            CtrBottom_BlitFrameEnd();
            draw = false;
        }
        gspWaitForVBlank();
        hidScanInput();
        down = hidKeysDown();
        if (down & KEY_TOUCH)
        {
            touchPosition touch;
            int hit;

            hidTouchRead(&touch);
            hit = CtrPokeTouch_SlotsHit(&screen, touch.px, touch.py);
            if (hit >= PT_SLOTS_HIT_ROW)
                CtrSlotsScreen_Tap(&screen, hit - PT_SLOTS_HIT_ROW);
            else if (hit >= 0)
                CtrSlotsScreen_Key(&screen, (CtrSlotsKey)hit);
            draw = true;
            continue;
        }
        for (size_t i = 0; i < sizeof(kKeys) / sizeof(kKeys[0]); ++i)
            if (down & kKeys[i].key)
            {
                CtrSlotsScreen_Key(&screen, kKeys[i].means);
                draw = true;
                break;
            }
    }
    free(canvas);
    CtrSlots_SetActive(dir, screen.chosen);
    CtrLog_Write(CTR_LOG_FS, "save slots: slot %d chosen", screen.chosen);
    return screen.chosen;
}
