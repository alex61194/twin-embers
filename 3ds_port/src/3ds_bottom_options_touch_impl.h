/* Part of 3ds_bottom.c: the touches on OPTIONS, its keypad, Mystery Gift and the Jukebox page. */
/* A touch on an OPTIONS row or the PAGE header: selected on touch-down, one step on release over the same zone
 * ("<" back, the value or ">" forward; the label only selects; on levels, the level touched; a page dot: that
 * page, the rest of the header: the next). Moving off or a held button cancels it. */
static void ProcessOptionsTouch(const CtrInput *in)
{
    int page = CtrOptions_PageOf(sOpt.sel);
    int base = CtrOptions_PageBase(page);
    int pageCount = CtrOptions_PageCount();
    int pageRows = CtrOptions_PageRows(page);
    int hitPage = in->touchActive && pageCount > 1 && CtrPokeTouch_HitOptPage((int)in->touchX, (int)in->touchY);
    int dot = hitPage ? CtrPokeTouch_OptPageDot((int)in->touchX, (int)in->touchY, pageCount) : -1;
    int relRow = 0, zone = PT_OPT_ZONE_NONE;
    int on = in->touchActive && CtrPokeTouch_OptionHit((int)in->touchX, (int)in->touchY,
                                                       pageRows, &relRow, &zone);
    int globalRow = base + relRow;

    if (CtrGiftScreen_On()) {               /* so does Mystery Gift */
        CtrPokeTouchGift gift;
        char bar[3][PT_BAR_LEN];

        CtrGiftScreen_Fill(&gift, bar);
        CtrGiftScreen_Touch(in->touchDown, in->touchActive, in->touchActive ? CtrPokeTouch_GiftHit(&gift, (int)in->touchX, (int)in->touchY) : -1);
        sOpt.down = sOpt.inside = sOpt.pageDown = sOpt.pageInside = 0;
        return;
    }
    if (CtrOptions_PadOn()) {               /* the private room's keypad takes the touches while it is open */
        CtrOptions_PadTouch(in->touchDown, in->touchActive, in->touchActive ? CtrPokeTouch_PadHit((int)in->touchX, (int)in->touchY) : -1);
        return;
    }
    if (in->touchActive && CtrOptions_IsJukebox(sOpt.sel)) {    /* the Jukebox page: its lists in place of the rows */
        int hit = CtrPokeTouch_JukeHit(sOpt.sel - base, CtrOptions_Get(sOpt.sel), CtrOptions_Count(sOpt.sel), (int)in->touchX, (int)in->touchY, &relRow, &zone);

        if (hit >= 0) {
            on = hit;
            globalRow = base + relRow;
        }
    }
    if (on && CtrOptions_IsLevels(globalRow) && zone != PT_OPT_ZONE_LABEL)
        zone = PT_OPT_ZONE_SEG + CtrPokeTouch_OptionSegment((int)in->touchX, CtrOptions_Count(globalRow));
    if (in->held & 0x3ffu) {
        sOpt.down = sOpt.inside = 0;
        sOpt.pageDown = sOpt.pageInside = 0;
        return;
    }
    if (in->touchDown) {
        sOpt.pageDown = sOpt.pageInside = hitPage;
        sOpt.pageTarget = dot;
        sOpt.down = sOpt.inside = on;
        if (on) {
            sOpt.row = globalRow;
            sOpt.zone = zone;
            sOpt.sel = globalRow;
        }
        return;
    }
    if (sOpt.pageDown) {
        if (in->touchActive) {
            sOpt.pageInside = hitPage && dot == sOpt.pageTarget;
            return;
        }
        int pageInside = sOpt.pageInside;
        sOpt.pageDown = sOpt.pageInside = 0;
        if (pageInside) {
            sOpt.sel = CtrOptions_PageBase(sOpt.pageTarget >= 0 && sOpt.pageTarget < pageCount ? sOpt.pageTarget : pageCount > 0 ? (page + 1) % pageCount : 0);
        }
        return;
    }
    if (!sOpt.down)
        return;
    if (in->touchActive) {
        sOpt.inside = on && globalRow == sOpt.row && zone == sOpt.zone;
        return;
    }
    if (sOpt.inside && sOpt.zone >= PT_OPT_ZONE_SEG)
        CtrOptions_Set(sOpt.row, sOpt.zone - PT_OPT_ZONE_SEG);
    else if (sOpt.inside && sOpt.zone != PT_OPT_ZONE_LABEL)
        CtrOptions_Step(sOpt.row, sOpt.zone == PT_OPT_ZONE_PREV ? -1 : 1);
    else if (sOpt.inside)
        CtrOptions_Activate(sOpt.row);
    sOpt.down = sOpt.inside = 0;
    if (CtrOptions_GiftAsked())
        CtrGiftScreen_Open();
}
