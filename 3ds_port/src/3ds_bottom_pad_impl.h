/* Part of 3ds_bottom.c: the D-pad on the screens that only took a touch (HOME and its map, its panel and notebook, OPTIONS and its pages,
 * the Box's SORT). SELECT hands the D-pad to the lower screen and gives it back; meanwhile the game gets no button, so nobody walks.
 * A is a touch on the cursor's target, made up here and read by the same code a finger goes to, so the two can never disagree. */

enum { PAD_CTX_NONE, PAD_CTX_HOME, PAD_CTX_PANEL, PAD_CTX_BOOK, PAD_CTX_OPTIONS, PAD_CTX_KEYPAD, PAD_CTX_GIFT, PAD_CTX_SORT };
enum { PAD_HOME_STATUS = 100, PAD_HOME_MINUS, PAD_HOME_PLUS, PAD_HOME_RIBBON, PAD_HOME_FLY, PAD_HOME_MAP };
#define PAD_REPEAT_WAIT 18      /* frames a direction is held before it repeats, then every PAD_REPEAT_EVERY */
#define PAD_REPEAT_EVERY 5
#define PAD_RESCAN 20           /* the targets are looked for again on a press, and this often: a scan asks the screen thousands of times */

static CtrPokeTouchGift sPadGift;   /* the Mystery Gift screen as it is, for the scan */

static int PadHitAt(int x, int y, void *ctx)
{
    int which = *(const int *)ctx, hit;

    switch (which) {
    case PAD_CTX_HOME: {
        int gx, gy, id, zoom;

        if (CtrPokeTouch_HomeStatusHit(x, y))
            return PAD_HOME_STATUS;
        if (sHome.valid && CtrPokeTouch_FlyHit(x, y))
            return PAD_HOME_FLY;
        id = CtrPokeTouch_HitTest(x, y);
        if (id != PT_NONE)
            return FieldEnabled(id) ? id : -1;
        if ((zoom = CtrPokeTouch_HomeZoomHit(x, y)) != 0)
            return zoom > 0 ? PAD_HOME_PLUS : PAD_HOME_MINUS;
        if (CtrPokeTouch_HomeRibbonHit(x, y))
            return PAD_HOME_RIBBON;
        return CtrPokeTouch_ViewportToGba(x, y, &gx, &gy) ? PAD_HOME_MAP : -1;
    }
    case PAD_CTX_PANEL:
        hit = CtrPokeTouch_HomePanelHit(x, y);
        if (hit == PT_PANEL_OUT || (hit == PT_PANEL_STATS && !HomePageNext(0)))
            return -1;
        return hit;
    case PAD_CTX_BOOK:
        return CtrPokeTouch_NotebookHit(&sShown.touch, x, y);
    case PAD_CTX_KEYPAD:
        return CtrPokeTouch_PadHit(x, y);
    case PAD_CTX_GIFT:
        return CtrPokeTouch_GiftHit(&sPadGift, x, y);
    case PAD_CTX_SORT:
        hit = CtrPokeTouch_BoxHit(&sShown.touch, x, y);
        return hit >= ST_HIT_SORT_MODE && hit <= ST_HIT_SORT_BACK ? hit : -1;
    default:
        return -1;
    }
}

/* Which screen the D-pad would work on now. */
static int PadContext(int mode)
{
    if (!sEnabled || !sHaveShown || sShown.mode != mode || sPendingScreen != PT_NONE)
        return PAD_CTX_NONE;
    if (mode == MODE_STORAGE_BOX)
        return sBoxSortOpen && sShown.touch.box.on ? PAD_CTX_SORT : PAD_CTX_NONE;
    if (mode != MODE_FIELD || sSession.active || SaveActive() || CtrPokeTouch_StartMenuOpen())
        return PAD_CTX_NONE;
    if (OptionsActive())
        return CtrGiftScreen_On() ? PAD_CTX_GIFT : CtrOptions_PadOn() ? PAD_CTX_KEYPAD : PAD_CTX_OPTIONS;
    if (!CtrPokeTouch_HomeLayout())
        return PAD_CTX_NONE;
    if (sHomePanel)
        return sHomeStats && CtrPokeTouch_NotebookOn(&sShown.touch) ? PAD_CTX_BOOK : PAD_CTX_PANEL;
    return PAD_CTX_HOME;
}

static void PadOff(void)
{
    if (sPad.on)
        sPad.swallow = CtrInput_Get()->held;    /* what is held now does not reach the game until let go */
    sPad.on = sPad.map = 0;
    sPad.touch = 0;
    sPad.count = 0;
    sPad.ctx = PAD_CTX_NONE;
}

/* The game gets no button while the D-pad is the lower screen's. */
static uint16_t PadFilterKeys(uint16_t held)
{
    sPad.swallow &= held;
    held &= (uint16_t)~sPad.swallow;
    if (sPad.on && !sPad.locked)
        return 0;
    if (sPad.free)
        held &= (uint16_t)~K_SELECT;            /* SELECT switches screens there; X still uses the registered item */
    return held;
}

static uint16_t PadPressed(const CtrInput *in)
{
    uint16_t dirs = in->held & (K_UP | K_DOWN | K_LEFT | K_RIGHT);

    if (in->down & dirs)
        sPad.repeat = PAD_REPEAT_WAIT;
    else if (dirs && sPad.repeat && --sPad.repeat == 0) {
        sPad.repeat = PAD_REPEAT_EVERY;
        return (uint16_t)(in->down | dirs);
    }
    return in->down;
}

/* The places of the map shown, one target each: the towns, the routes and the caves, so a press goes from one to the next. */
static int PadPlaces(CtrPadTarget *out, int max)
{
    int group = sHome.view - 1, n = 0;

    for (int cy = 0; group >= 0 && cy < 15; ++cy)
        for (int cx = 0; cx < 22; ++cx) {
            int x, y, mapsec, dungeon, code, i, wx, wy;

            if (!HomeFind(group, cx, cy, &x, &y, &mapsec, &dungeon) || !CtrPokeTouch_HomeCellWorld(x, y, &wx, &wy))
                continue;
            code = mapsec != MAPSEC_NONE_VALUE ? mapsec : 0x1000 + dungeon;
            if ((i = CtrPad_Find(out, n, code)) >= 0 || n >= max)
                continue;
            out[n] = (CtrPadTarget){code, (int16_t)(wx - 1), (int16_t)(wy - 1), 2, 2, (int16_t)x, (int16_t)y};
            ++n;
        }
    return n;
}

static void PadSelectPlace(const CtrPadTarget *t)
{
    int group = sHome.view - 1, x, y, mapsec, dungeon;

    if (!HomeFind(group, t->px, t->py, &x, &y, &mapsec, &dungeon))
        return;
    sHome.valid = 1;
    sHome.x = x; sHome.y = y;
    sHome.group = group; sHome.version = CtrPokeTouch_MapVersion();
    sHome.mapsec = mapsec; sHome.dungeon = dungeon;
    sHome.frames = 0;
    CtrPokeTouch_HomeReveal(sHome.zoom, &sHome.panX, &sHome.panY, x, y);
}

static int PadPlaceNow(const CtrPadTarget *t, int n)
{
    if (!sHome.valid || sHome.group != sHome.view - 1)
        return -1;
    return CtrPad_Find(t, n, sHome.mapsec != MAPSEC_NONE_VALUE ? sHome.mapsec : 0x1000 + sHome.dungeon);
}

/* The map's own cursor: the D-pad goes from place to place, A flies to the chosen one, L and R zoom, B goes back to the buttons. */
static void PadMap(uint16_t pressed)
{
    CtrPadTarget places[CTR_PAD_TARGETS];
    int n, at, next;

    if (!pressed && sHome.valid && sHome.group == sHome.view - 1)
        return;
    n = PadPlaces(places, CTR_PAD_TARGETS);
    at = next = PadPlaceNow(places, n);
    if (n == 0)
        return;
    if (pressed & K_B) {
        sPad.map = 0;
        sHome.valid = 0;
        if (sFlyPick) {
            sFlyPick = 0;
            CtrPartyMenu_ClearFlyChoice();
        }
        return;
    }
    if (at < 0) {                           /* nothing chosen yet, or another map: the first press takes the nearest to the middle */
        long best = -1;

        for (int i = 0; i < n; ++i) {
            long dx = places[i].x + 1 - sHome.panX, dy = places[i].y + 1 - sHome.panY, d = dx * dx + dy * dy;

            if (best < 0 || d < best) {
                best = d;
                next = i;
            }
        }
        PadSelectPlace(&places[next]);
        return;
    }
    if (pressed & K_UP)
        next = CtrPad_Move(places, n, at, CTR_PAD_UP);
    else if (pressed & K_DOWN)
        next = CtrPad_Move(places, n, at, CTR_PAD_DOWN);
    else if (pressed & K_LEFT)
        next = CtrPad_Move(places, n, at, CTR_PAD_LEFT);
    else if (pressed & K_RIGHT)
        next = CtrPad_Move(places, n, at, CTR_PAD_RIGHT);
    if (next != at)
        PadSelectPlace(&places[next]);
    if (pressed & (CTR_KEY_L | CTR_KEY_R))
        HomeZoom(pressed & CTR_KEY_R ? 1 : -1);
    if ((pressed & K_A) && sHome.mapsec != MAPSEC_NONE_VALUE && CtrPokeTouch_FlyStatus((unsigned)sHome.mapsec) == PT_FLY_OK) {
        CtrPokeTouch_RequestFly((unsigned)sHome.mapsec);
        sHome.valid = 0;
        sFlyPick = 0;
        PadOff();
    }
}

static void PadOptionActivate(int row)
{
    int pad = CtrOptions_PadOn();

    CtrOptions_Activate(row);
    if (CtrOptions_GiftAsked())
        CtrGiftScreen_Open();
    else if (CtrOptions_PadOn() == pad)
        CtrOptions_Step(row, 1);
}

/* OPTIONS: its own selected row is the cursor. UP and DOWN go round the page's rows, L and R turn the pages. */
static void PadOptions(uint16_t pressed)
{
    int page = CtrOptions_PageOf(sOpt.sel), pages = CtrOptions_PageCount();
    int juke = CtrOptions_IsJukebox(sOpt.sel), base = CtrOptions_PageBase(page), onPage = CtrOptions_PageRows(page);

    sOpt.down = sOpt.inside = sOpt.pageDown = sOpt.pageInside = 0;
    if (pages > 1 && (pressed & (CTR_KEY_L | CTR_KEY_R)))
        sOpt.sel = CtrOptions_PageBase((page + (pressed & CTR_KEY_R ? 1 : pages - 1)) % pages);
    else if (juke && (pressed & (K_UP | K_DOWN)))
        CtrOptions_Step(sOpt.sel, pressed & K_UP ? -1 : 1);
    else if (juke && (pressed & (K_LEFT | K_RIGHT)))
        sOpt.sel = CtrOptions_IsJukebox(sOpt.sel + 1) ? sOpt.sel + 1 : sOpt.sel - 1;     /* Music and Cries */
    else if (juke && (pressed & K_A))
        CtrOptions_Set(sOpt.sel, CtrOptions_Get(sOpt.sel));                              /* the chosen one again */
    else if (onPage > 0 && (pressed & (K_UP | K_DOWN)))
        sOpt.sel = base + (sOpt.sel - base + (pressed & K_DOWN ? 1 : onPage - 1)) % onPage;
    else if (pressed & (K_LEFT | K_RIGHT))
        CtrOptions_Step(sOpt.sel, pressed & K_LEFT ? -1 : 1);
    else if (pressed & K_A)
        PadOptionActivate(sOpt.sel);
}

/* The targets of the screen and the cursor's move over them; A leaves a touch to be made. */
static void PadTargets(int ctx, int mode, uint16_t pressed)
{
    static CtrPadTarget t[CTR_PAD_TARGETS];
    int which = ctx, n = sPad.count, at;

    if (pressed || !n || ++sPad.age >= PAD_RESCAN) {
        char bar[3][PT_BAR_LEN];

        if (ctx == PAD_CTX_GIFT)
            CtrGiftScreen_Fill(&sPadGift, bar);
        n = CtrPad_Scan(PadHitAt, &which, CTR_BOTTOM_WIDTH, CTR_BOTTOM_HEIGHT, t, CTR_PAD_TARGETS);
        sPad.age = 0;
    }
    at = CtrPad_Find(t, n, sPad.code);
    if (n == 0) {
        sPad.count = 0;
        return;
    }
    if (at < 0)
        at = ctx == PAD_CTX_HOME && CtrPad_Find(t, n, PT_POKEMON) >= 0 ? CtrPad_Find(t, n, PT_POKEMON) : 0;
    if (pressed & K_UP)
        at = CtrPad_Move(t, n, at, CTR_PAD_UP);
    else if (pressed & K_DOWN)
        at = CtrPad_Move(t, n, at, CTR_PAD_DOWN);
    else if (pressed & K_LEFT)
        at = CtrPad_Move(t, n, at, CTR_PAD_LEFT);
    else if (pressed & K_RIGHT)
        at = CtrPad_Move(t, n, at, CTR_PAD_RIGHT);
    sPad.code = t[at].code;
    sPad.rect = (CtrPokeTouchRect){t[at].x, t[at].y, t[at].w, t[at].h};
    sPad.count = n;
    if (pressed & K_A) {
        if (ctx == PAD_CTX_HOME && sPad.code == PAD_HOME_MAP) {
            sPad.map = 1;
            PadMap(0);
            return;
        }
        sPad.touch = 2;
        sPad.x = t[at].px;
        sPad.y = t[at].py;
        sPad.mode = mode;
    }
}

/* Every frame, before the touches are read: what the buttons do to the lower screen, and the input it is to read: the console's own, or the
 * touch A makes. */
static const CtrInput *PadInput(int mode, const CtrInput *in)
{
    static CtrInput made;
    static int sLast;
    int ctx = PadContext(mode);
    uint16_t pressed;

    sPad.locked = mode == MODE_FIELD && !OptionsActive() && !SaveActive() && !CtrPokeTouch_Enabled(PT_BAG);
    sPad.lockedFrames = sPad.locked ? sPad.lockedFrames + 1 : 0;
    sPad.free = (ctx != PAD_CTX_NONE && ctx != PAD_CTX_SORT && !sPad.locked) ? 1 : 0;
    if (ctx == PAD_CTX_SORT) {                  /* the Box's SORT screen takes the D-pad as it opens */
        if (!sPad.on) {
            sPad.on = 1;
            sPad.code = -1;
        }
    } else if (sPad.on && ((mode != MODE_FIELD && !(mode == MODE_OFF && CtrBottom_IsFieldTransition())) || sPad.ctx == PAD_CTX_SORT
                           || sPad.lockedFrames > 30)) {
        PadOff();                               /* a menu, a battle or a long script took over */
    } else if ((in->physicalDown & CTR_KEY_SELECT) && !(in->physicalHeld & (CTR_KEY_L | CTR_KEY_R)) && sPad.free) {
        if (sPad.on) {
            PadOff();
        } else {
            sPad.on = 1;
            sPad.code = -1;
        }
    }
    if (sFlyPick && !sPad.on && ctx == PAD_CTX_HOME && !sPad.locked) {   /* FLY from the Party: straight to the map */
        sPad.on = sPad.map = 1;
        sPad.code = PAD_HOME_MAP;
    }
    if (!sPad.on || sPad.locked || ctx == PAD_CTX_NONE) {
        sPad.touch = 0;
        sPad.count = 0;
        return in;
    }
    if (ctx != sPad.ctx) {
        sPad.ctx = ctx;
        sPad.count = 0;
        if (ctx != PAD_CTX_HOME) {
            sPad.code = -1;
            sPad.map = 0;
        } else if (sLast) {
            sPad.code = sLast;                  /* back on HOME: where the cursor left from */
        }
    }
    if (in->touchActive) {                      /* a finger comes first */
        sPad.touch = 0;
        return in;
    }
    made = *in;
    made.held = made.down = made.physicalHeld = made.physicalDown = 0;
    made.touchDown = made.touchUp = made.touchActive = false;
    if (sPad.touch) {                           /* the made-up touch: one frame down, the next up */
        if (sPad.mode != mode) {
            sPad.touch = 0;
        } else if (sPad.touch-- == 2) {
            made.touchDown = made.touchActive = true;
            made.touchX = (uint16_t)sPad.x;
            made.touchY = (uint16_t)sPad.y;
        }
        return &made;
    }
    pressed = PadPressed(in);
    if (ctx == PAD_CTX_OPTIONS || ctx == PAD_CTX_KEYPAD || ctx == PAD_CTX_GIFT) {
        if ((pressed & K_B) && ctx == PAD_CTX_OPTIONS) {
            if (BackEnabled(mode))
                BackPress(mode);
            return &made;
        }
    }
    if (ctx == PAD_CTX_OPTIONS) {
        PadOptions(pressed);
    } else if (ctx == PAD_CTX_HOME && sPad.map) {
        PadMap(pressed);
    } else {
        if (pressed & K_B) {                    /* B: out of what is open; on HOME itself, back to walking */
            if (ctx == PAD_CTX_HOME)
                PadOff();
            else if (ctx == PAD_CTX_PANEL)
                sHomePanel = sHomeStats = 0;
            else if (ctx == PAD_CTX_BOOK)
                sHomeStats = 0;
            else if (ctx == PAD_CTX_KEYPAD)
                CtrOptions_PadClose();
            else if (ctx == PAD_CTX_GIFT)
                CtrGiftScreen_Close();
            else if (ctx == PAD_CTX_SORT) {
                sBoxSortOpen = 0;
                PadOff();
            }
            return &made;
        }
        PadTargets(ctx, mode, pressed);
        if (ctx == PAD_CTX_HOME && sPad.count)
            sLast = sPad.code;
    }
    return &made;
}

/* What the picture shows of it: a ring round the cursor's target (OPTIONS and the map have cursors of their own). */
static void PadSnapshot(CtrPokeTouchView *t, int mode)
{
    int ctx = PadContext(mode);

    if (!sPad.on || sPad.locked || !sPad.count || ctx != sPad.ctx || ctx == PAD_CTX_OPTIONS || (ctx == PAD_CTX_HOME && sPad.map))
        return;
    t->padOn = 1;
    t->padRect = sPad.rect;
}
