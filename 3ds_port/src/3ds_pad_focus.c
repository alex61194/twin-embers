#include <limits.h>
#include "3ds_pad_focus.h"

int CtrPad_Find(const CtrPadTarget *t, int n, int code)
{
    for (int i = 0; i < n; ++i)
        if (t[i].code == code)
            return i;
    return -1;
}

int CtrPad_Scan(CtrPadHit hit, void *ctx, int width, int height, CtrPadTarget *out, int max)
{
    static int x1[CTR_PAD_TARGETS], y1[CTR_PAD_TARGETS];
    static long best[CTR_PAD_TARGETS];
    int n = 0, last = -1;

    if (max > CTR_PAD_TARGETS)
        max = CTR_PAD_TARGETS;
    for (int y = 1; y < height; y += CTR_PAD_STEP)
        for (int x = 1; x < width; x += CTR_PAD_STEP) {
            int code = hit(x, y, ctx), i;

            if (code < 0)
                continue;
            i = last >= 0 && out[last].code == code ? last : CtrPad_Find(out, n, code);
            if (i < 0) {
                if (n >= max)
                    continue;
                i = n++;
                out[i].code = code;
                out[i].x = (int16_t)x;
                out[i].y = (int16_t)y;
                x1[i] = x;
                y1[i] = y;
                best[i] = LONG_MAX;
            }
            last = i;
            if (x < out[i].x)
                out[i].x = (int16_t)x;
            if (x > x1[i])
                x1[i] = x;
            if (y > y1[i])
                y1[i] = y;
        }
    for (int i = 0; i < n; ++i) {
        out[i].w = (int16_t)(x1[i] - out[i].x + 1);
        out[i].h = (int16_t)(y1[i] - out[i].y + 1);
    }
    /* A box may hold other targets (the map holds its zoom buttons): the touch point must be the code's own. */
    for (int y = 1; y < height; y += CTR_PAD_STEP)
        for (int x = 1; x < width; x += CTR_PAD_STEP) {
            int code = hit(x, y, ctx), i = code < 0 ? -1 : CtrPad_Find(out, n, code);
            long dx, dy;

            if (i < 0)
                continue;
            dx = 2 * x - (2 * out[i].x + out[i].w - 1);
            dy = 2 * y - (2 * out[i].y + out[i].h - 1);
            if (dx * dx + dy * dy < best[i]) {
                best[i] = dx * dx + dy * dy;
                out[i].px = (int16_t)x;
                out[i].py = (int16_t)y;
            }
        }
    return n;
}

int CtrPad_Move(const CtrPadTarget *t, int n, int from, int dir)
{
    int pick = from, score = INT_MAX, horizontal = dir == CTR_PAD_LEFT || dir == CTR_PAD_RIGHT;
    int sign = dir == CTR_PAD_LEFT || dir == CTR_PAD_UP ? -1 : 1;

    if (from < 0 || from >= n)
        return n > 0 ? 0 : -1;
    for (int i = 0; i < n; ++i) {
        const CtrPadTarget *a = &t[from], *b = &t[i];
        int cx = (2 * b->x + b->w) - (2 * a->x + a->w), cy = (2 * b->y + b->h) - (2 * a->y + a->h);    /* twice the middles' distance */
        int along = sign * (horizontal ? cx : cy), across = horizontal ? cy : cx;
        int gap = horizontal ? (b->y > a->y + a->h ? b->y - a->y - a->h : a->y > b->y + b->h ? a->y - b->y - b->h : 0)
                             : (b->x > a->x + a->w ? b->x - a->x - a->w : a->x > b->x + b->w ? a->x - b->x - b->w : 0);
        int s;

        if (i == from || along <= 0)
            continue;
        if (across < 0)
            across = -across;
        if (a->w > 2 && b->w > 2)
            s = along + 8 * gap + across / 2;   /* keys: in line first, then the nearest */
        else
            s = along + 2 * across + (across > 2 * along ? 100000 : 0);     /* the map's points: the nearest within a cone */
        if (s < score) {
            score = s;
            pick = i;
        }
    }
    return pick;
}
