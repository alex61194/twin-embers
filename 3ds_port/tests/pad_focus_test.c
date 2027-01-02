#include <assert.h>
#include <stdio.h>
#include "3ds_pad_focus.h"

/* Two columns of two buttons round a big middle that holds a small button of its own. */
static int Hit(int x, int y, void *ctx)
{
    (void)ctx;
    if (x < 35)
        return y >= 40 && y < 76 ? 0 : y >= 80 && y < 116 ? 1 : -1;
    if (x >= 285)
        return y >= 40 && y < 76 ? 2 : y >= 80 && y < 116 ? 3 : -1;
    if (x >= 250 && x < 270 && y >= 90 && y < 110)
        return 5;
    return x >= 40 && x < 280 && y >= 40 && y < 200 ? 4 : -1;
}

int main(void)
{
    CtrPadTarget t[CTR_PAD_TARGETS];
    int n = CtrPad_Scan(Hit, NULL, 320, 240, t, CTR_PAD_TARGETS);
    int i0, i1, i2, map, zoom;

    assert(n == 6);
    i0 = CtrPad_Find(t, n, 0), i1 = CtrPad_Find(t, n, 1), i2 = CtrPad_Find(t, n, 2);
    map = CtrPad_Find(t, n, 4), zoom = CtrPad_Find(t, n, 5);
    for (int i = 0; i < n; ++i)
        assert(Hit(t[i].px, t[i].py, NULL) == t[i].code);
    assert(CtrPad_Move(t, n, i0, CTR_PAD_DOWN) == i1);
    assert(CtrPad_Move(t, n, i1, CTR_PAD_UP) == i0);
    assert(CtrPad_Move(t, n, i0, CTR_PAD_UP) == i0);          /* nothing that way: it stays */
    assert(CtrPad_Move(t, n, i0, CTR_PAD_RIGHT) == map);
    assert(CtrPad_Move(t, n, map, CTR_PAD_RIGHT) == zoom);
    assert(t[CtrPad_Move(t, n, zoom, CTR_PAD_RIGHT)].code >= 2 && t[CtrPad_Move(t, n, zoom, CTR_PAD_RIGHT)].code <= 3);
    assert(CtrPad_Move(t, n, i2, CTR_PAD_LEFT) == zoom);
    assert(CtrPad_Move(t, n, -1, CTR_PAD_LEFT) == 0);
    {   /* Points, as the map's places: the nearest inside the cone, not a far one that happens to be in line. */
        const CtrPadTarget p[] = {{1, 100, 100, 2, 2, 0, 0}, {2, 108, 70, 2, 2, 0, 0}, {3, 100, 10, 2, 2, 0, 0}, {4, 180, 96, 2, 2, 0, 0}};

        assert(CtrPad_Move(p, 4, 0, CTR_PAD_UP) == 1);
        assert(CtrPad_Move(p, 4, 0, CTR_PAD_RIGHT) == 3);
        assert(CtrPad_Move(p, 4, 1, CTR_PAD_UP) == 2);
    }
    puts("pad_focus_test: ok");
    return 0;
}
