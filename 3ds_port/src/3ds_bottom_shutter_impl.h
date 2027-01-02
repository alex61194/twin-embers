/* The Poke Ball's change of screen (3ds_ball_shutter_impl.h draws it), included by 3ds_bottom.c after the battle's wipe: between two whole screens the
 * ball closes over the one shown and opens on the new one, one step a frame. The canvas holds the new screen from the first step and goes on being
 * updated under it; touches and keys work meanwhile. The two pictures it needs are taken from the heap the first time: with no room there is no
 * animation and the screen changes at once, as before. */
static struct {
    int step;                                           /* 0: none running, else the step to show next + 1 */
    uint16_t *from, *out;
    int fromButton, toButton;
} sShutter;

static int ShutterKind(const Snapshot *s)
{
    if (s->summaryUi)
        return PT_KIND_SUMMARY;
    if (s->battleUi)
        return s->battle.state == BUI_PARTY ? PT_KIND_PARTY : s->battle.state == BUI_BAG ? PT_KIND_BAG : PT_KIND_BATTLE;
    return s->mode == MODE_OFF && !sSession.active ? PT_KIND_NONE : CtrPokeTouch_ScreenKind(&s->touch);
}

static int ShutterButton(const Snapshot *s, int kind)
{
    if (kind == PT_KIND_PARTY && s->battle.pty.mode == BUI_PTY_FORCED)
        return 0;
    return kind != PT_KIND_HOME && kind != PT_KIND_BATTLE && kind != PT_KIND_SAVE && kind != PT_KIND_BOX;
}

/* Before the canvas takes the new screen: keeps the one shown and starts, when both are whole screens and not the same one. */
static void ShutterBegin(const Snapshot *shown, const Snapshot *next)
{
    int a = ShutterKind(shown), b = ShutterKind(next);

    if (sGpu || a == PT_KIND_NONE || b == PT_KIND_NONE || a == b)
        return;
    if (!sShutter.from && !(sShutter.from = malloc(2 * sizeof(sCanvas))))
        return;
    sShutter.out = sShutter.from + CTR_BOTTOM_WIDTH * CTR_BOTTOM_HEIGHT;
    memcpy(sShutter.from, sCanvas, sizeof(sCanvas));
    sShutter.fromButton = ShutterButton(shown, a);
    sShutter.toButton = ShutterButton(next, b);
    sShutter.step = 1;
}

/* Shows the next step; 0 when none is running (the caller presents what it changed). */
static int ShutterStep(void)
{
    if (!sShutter.step)
        return 0;
    if (sGpu || sShutter.step > CtrPokeTouch_ShutterSteps()) {
        sShutter.step = 0;
        PresentRect(0, 0, CTR_BOTTOM_WIDTH, CTR_BOTTOM_HEIGHT);
        return 1;
    }
    CtrPokeTouch_Shutter(sShutter.out, sShutter.from, sCanvas, sShutter.step - 1, sShutter.fromButton, sShutter.toButton);
    CtrBottom_BlitRect(sShutter.out, 0, 0, CTR_BOTTOM_WIDTH, CTR_BOTTOM_HEIGHT);
    ++sShutter.step;
    return 1;
}
