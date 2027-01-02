/* The change of screen in the Poke Ball style: the red half of the ball comes down over the screen that was, the white one meets it at the band, the
 * button goes to the middle and lights up, and the ball opens on the new screen. It is only a picture over two finished canvases
 * (3ds_bottom_shutter_impl.h presents it, a step a frame), so nothing waits for it. Included after 3ds_ball_frame_impl.h. */
#define BS_CLOSE 6                                      /* the steps of each part */
#define BS_FLASH 4
#define BS_OPEN 7

int CtrPokeTouch_ShutterSteps(void)
{
    return BS_CLOSE + BS_FLASH + BS_OPEN;
}

/* Which whole screen a view is, 0 for one the ball does not open on (a question of the field, the game's own picture ...). */
int CtrPokeTouch_ScreenKind(const CtrPokeTouchView *v)
{
    if (!sStyleBall || v->viewport || v->choice.on || v->learn.on || v->relearn.on || v->mail.on || v->name.on || v->ec.on)
        return PT_KIND_NONE;
    return v->options ? PT_KIND_OPTIONS : v->save ? PT_KIND_SAVE : v->card.on ? PT_KIND_CARD : v->dex.on ? PT_KIND_DEX : v->box.on ? PT_KIND_BOX
         : v->bag.on ? PT_KIND_BAG : v->home ? (v->homePanel && v->homeStats ? PT_KIND_NOTEBOOK : PT_KIND_HOME) : PT_KIND_NONE;
}

/* Rows y0 to y1 of column x from `src`, whose row y0 is `from`. */
static void BsRows(uint16_t *out, const uint16_t *src, int x, int y0, int y1, int from)
{
    if (y1 > y0)
        memcpy(out + (size_t)x * H + (H - (size_t)y1), src + (size_t)x * H + (H - (size_t)(from + y1 - y0)), (size_t)(y1 - y0) * sizeof(uint16_t));
}

/* Step `step` of the change from the picture `from` to `to`, into `out`. fromButton, toButton: the picture has the round button on the band (the
 * white half is then there already and the button leaves from its place or comes back to it); without it they come from under the screen. */
void CtrPokeTouch_Shutter(uint16_t *out, const uint16_t *from, const uint16_t *to, int step, int fromButton, int toButton)
{
    int closing = step < BS_CLOSE, opening = step >= BS_CLOSE + BS_FLASH, left = BS_CLOSE + BS_FLASH + BS_OPEN - 1 - step;
    /* How far it is closed, in 1/256: quick at first when it closes, and when it opens. */
    int p = closing ? 256 - 256 * (BS_CLOSE - 1 - step) * (BS_CLOSE - 1 - step) / (BS_CLOSE * BS_CLOSE) : opening ? 256 * left * left / (BS_OPEN * BS_OPEN) : 256;
    const uint16_t *under = closing ? from : to;
    int button = closing ? fromButton : toButton, band = BO_BAND_Y * p / 256, low = button ? BO_BAND_Y + 8 : H - (H - BO_BAND_Y - 8) * p / 256;

    if (!sTsBgReady)
        TsBgPrepare();
    memcpy(out, under, sizeof(uint16_t) * W * H);
    if (p <= 0)
        return;
    sCanvas = out;
    for (int x = 0; x < W; ++x)
        BsRows(out, sTsBg, x, 0, band, BO_BAND_Y - band);
    Fill(0, band, W, 8, BL_BAND);
    if (button) {                                        /* the picture's own button goes: the one that moves is drawn below */
        for (int x = BF_EXIT_X - BF_EXIT_R; x < BF_EXIT_X + BF_EXIT_R; ++x)
            BsRows(out, sTsBg, x, BF_EXIT_Y - BF_EXIT_R, BO_BAND_Y, BF_EXIT_Y - BF_EXIT_R);
        Fill(0, BO_BAND_Y, W, 8, BL_BAND);
    }
    Fill(0, low, W, H - low, BL_WHITE);
    {
        int x0 = button ? BF_EXIT_X : 160, y0 = button ? BF_EXIT_Y : H + 40, flash = step - BS_CLOSE;

        BfButton(x0 + (160 - x0) * p / 256, y0 + (180 - y0) * p / 256, BF_EXIT_R + 14 * p / 256, 0, 1, flash >= 1 && flash < BS_FLASH);
    }
}
