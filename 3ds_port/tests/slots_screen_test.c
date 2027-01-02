#include <stdlib.h>
#include <sys/stat.h>

#include "3ds_slots_screen.h"
#include "slots_fixture.h"

#define D "build/slots-screen-test"

static char gLines[CTR_SLOTS_ROWS][CTR_SLOTS_COLS + 1];

static void Dump(const CtrSlotsScreen *s, const char *title, FILE *out)
{
    int r;

    CtrSlotsScreen_Render(s, gLines);
    if (!out)
        return;
    fprintf(out, "## %s\n", title);
    for (r = 0; r < CTR_SLOTS_ROWS; ++r)
        fprintf(out, "%s\n", gLines[r]);
}

static int Exists(const char *p)
{
    FILE *f = fopen(p, "rb");
    if (f)
        fclose(f);
    return f != NULL;
}

int main(int argc, char **argv)
{
    CtrSlotsScreen s;
    char p1[256], bak[300], prev[300], aside[300];
    FILE *dump = argc > 1 ? fopen(argv[1], "w") : NULL;

    assert(system("rm -rf " D) == 0);
    mkdir("build", 0777);
    mkdir(D, 0777);
    assert(CtrSlots_Path(D, 1, p1, sizeof(p1)));
    snprintf(bak, sizeof(bak), "%s.bak", p1);
    snprintf(prev, sizeof(prev), "%s.bak.prev", p1);
    snprintf(aside, sizeof(aside), "%s.before-restore-1", p1);
    WriteSave(p1, "Ash", 12, 9, 0);
    WriteSave(bak, "Ash", 11, 8, 0);
    WriteSave(prev, "Ash", 9, 6, 0);
    {
        char p4[256];
        assert(CtrSlots_Path(D, 4, p4, sizeof(p4)));
        WriteSave(p4, "Brock", 40, 3, 0);
    }

    CtrSlotsScreen_Init(&s, D);
    assert(s.cursor == 0 && !s.done);
    Dump(&s, "list", dump);
    assert(strstr(gLines[4], "Ash") && strstr(gLines[4], "12:42"));
    assert(!strchr(gLines[5], ':') && strstr(gLines[7], "Brock"));

    /* copy slot 1 to the first free slot (2) */
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_X);
    Dump(&s, "copied", dump);
    assert(s.mode == 3);
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_A);                      /* any key closes the message */
    assert(s.cursor == 1 && s.slot[1].exists && !s.done);
    {
        char p2[256];
        assert(CtrSlots_Path(D, 2, p2, sizeof(p2)) && Exists(p2));
    }

    /* restore the older copy into slot 1: the save is kept */
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_UP);
    assert(s.cursor == 0);
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_Y);
    Dump(&s, "copies", dump);
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_DOWN);
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_A);
    Dump(&s, "ask", dump);
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_B);                      /* back out: nothing changed */
    assert(!Exists(aside));
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_A);
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_A);                      /* yes */
    Dump(&s, "done", dump);
    assert(Exists(aside));
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_B);
    assert(s.mode == 0 && s.cursor == 0 && s.slot[0].hours == 9);

    /* a slot with no backups says so; a tap picks, a second tap plays */
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_DOWN);
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_DOWN);
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_Y);
    Dump(&s, "no copy", dump);
    CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_A);
    CtrSlotsScreen_TapRow(&s, CTR_SLOTS_FIRST_ROW + 3);
    assert(s.cursor == 3 && !s.done);
    CtrSlotsScreen_TapRow(&s, CTR_SLOTS_FIRST_ROW + 3);
    assert(s.done && s.chosen == 4);

    /* a broken file is never started */
    {
        char p5[256];
        FILE *f;
        assert(CtrSlots_Path(D, 5, p5, sizeof(p5)));
        f = fopen(p5, "wb");
        fwrite("x", 1, 1, f);
        fclose(f);
        CtrSlotsScreen_Init(&s, D);
        s.cursor = 4;
        CtrSlotsScreen_Key(&s, CTR_SLOTS_KEY_A);
        assert(!s.done);
        Dump(&s, "broken", dump);
    }
    assert(!CtrSlotsScreen_Overflowed());
    if (dump)
        fclose(dump);
    assert(system("rm -rf " D) == 0);
    puts("slots_screen_test ok");
    return 0;
}
