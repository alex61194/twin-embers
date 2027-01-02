/* Poke Ball: OPTIONS' Jukebox page (included after 3ds_ball_options_impl.h). In place of its two rows, the card has the two lists as keys (music and
 * cries), a record at the left and six titles at the right with a rail. A tap on a title plays it; a tap on the rail goes to that part of the list.
 * The D-pad works as on any page: up and down change the list, left and right the title. CtrPokeTouch_JukeHit says all of it in OPTIONS' own words: a
 * row and a zone, where PT_OPT_ZONE_SEG + n is the value n. */
static void FXIcon(const CtrPokeTouchBoxMon *m, int cx, int cy);                    /* 3ds_field_box_impl.h */

static CtrPokeTouchRect BjTab(int i)
{
    CtrPokeTouchRect r = {(int16_t)(83 + i * 114), 11, 112, 20};
    return r;
}

static CtrPokeTouchRect BjRow(int i)
{
    CtrPokeTouchRect r = {158, (int16_t)(34 + i * 22), 139, 21};
    return r;
}

static const CtrPokeTouchRect sBjRail = {298, 34, 14, 131};

int CtrPokeTouch_JukeHit(int list, int value, int count, int x, int y, int *row, int *zone)
{
    if (!sBallFull)
        return -1;                                      /* the earlier style has the two rows */
    for (int i = 0; i < 2; ++i) {
        CtrPokeTouchRect r = BjTab(i);

        if (UiIn(&r, x, y)) {
            *row = i;
            *zone = PT_OPT_ZONE_LABEL;
            return 1;
        }
    }
    *row = list;
    for (int i = 0; i < PT_JUKE_ROWS; ++i) {
        CtrPokeTouchRect r = BjRow(i);

        if (i + CtrPokeTouch_JukeFirst(value, count) < count && UiIn(&r, x, y)) {
            *zone = PT_OPT_ZONE_SEG + CtrPokeTouch_JukeFirst(value, count) + i;
            return 1;
        }
    }
    if (UiIn(&sBjRail, x, y) && count > 1) {
        *zone = PT_OPT_ZONE_SEG + (y - sBjRail.y) * (count - 1) / (sBjRail.h - 1);
        return 1;
    }
    return 0;
}

static void BallJukebox(const CtrPokeTouchView *v)
{
    const CtrPokeTouchJuke *j = &v->optJuke;
    static const char *const tab[2] = {CTR_TR("Music", "M\xC3\xBAsica", "Musik", "Musique"), CTR_TR("Cries", "Gritos", "Rufe", "Cris")};
    int cx = 118, cy = 92, first = CtrPokeTouch_JukeFirst(j->value, j->count), playing = j->list || j->value;

    for (int i = 0; i < 2; ++i) {
        CtrPokeTouchRect r = BjTab(i);

        BmPill(&r, tab[i], i == j->list, 0, 1);
    }
    if (j->list && j->mon.species) {                    /* the Pokemon whose cry it is */
        BfPlate(cx, cy, 34, BF_CREAM);
        FXIcon(&j->mon, cx, cy + 1);
    } else {                                            /* a record with the ball for a label */
        BfDisc(cx, cy, 34, BL_BAND);
        for (int r = 30; r > 18; r -= 5) {
            BfDisc(cx, cy, r, UI_RGB(58, 54, 62));
            BfDisc(cx, cy, r - 1, BL_BAND);
        }
        BfDisc(cx, cy, 16, playing ? UI_RGB(232, 56, 44) : UI_RGB(150, 142, 146));
        for (int dy = 0; dy < 16; ++dy)
            for (int dx = -16; dx < 16; ++dx)
                if ((2 * dx + 1) * (2 * dx + 1) + (2 * dy + 1) * (2 * dy + 1) <= 1024)
                    Px(cx + dx, cy + dy, EM_WHITE);
        Fill(cx - 16, cy - 2, 32, 4, BL_BAND);
        BfDisc(cx, cy, 6, BL_BAND);
        BfDisc(cx, cy, 4, EM_WHITE);
    }
    {
        char at[16];

        snprintf(at, sizeof(at), "%d/%d", j->list ? j->value + 1 : j->value, j->list ? j->count : j->count - 1);
        UiText(at, cx - UiTextWidth(at, 1) / 2, 140, BM_DIM, BM_CARD_FACE, 1, 156);
    }
    for (int i = 0; i < PT_JUKE_ROWS && first + i < j->count; ++i) {
        CtrPokeTouchRect r = BjRow(i);
        int on = first + i == j->value, x = r.x + (on ? 20 : 8);
        char fit[40];

        BfPill(r.x, r.y, r.w, r.h, on, 0);
        if (on)
            BfCursor(r.x + 6, r.y + 5);
        Em2Fit(j->name[i], r.x + r.w - 6 - x, fit, sizeof(fit));
        UiText(fit, x, r.y + 6, on ? BL_REDTXT : EM_WHITE, BfPillFace(on, 0), 1, r.x + r.w - 3);
    }
    BfRail(sBjRail.x + 3, sBjRail.y, sBjRail.h, first, PT_JUKE_ROWS, j->count);
}
