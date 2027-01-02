#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "3ds_slots.h"

#define D "build/slots-test"

#include "slots_fixture.h"

static int Same(const char *a, const char *b)
{
    FILE *x = fopen(a, "rb"), *y = fopen(b, "rb");
    int same = x && y, cx, cy;

    while (same)
    {
        cx = fgetc(x);
        cy = fgetc(y);
        if (cx != cy)
            same = 0;
        if (cx == EOF)
            break;
    }
    if (x) fclose(x);
    if (y) fclose(y);
    return same;
}

int main(void)
{
    char p1[256], p2[256], p3[256], bak[300], big[300];
    CtrSlotInfo info;
    FILE *f;

    assert(system("rm -rf " D) == 0);
    mkdir("build", 0777);
    mkdir(D, 0777);
    assert(CtrSlots_Path(D, 1, p1, sizeof(p1)) && strcmp(p1, D "/twinembers.sav") == 0);
    assert(CtrSlots_Path(D, 2, p2, sizeof(p2)) && strcmp(p2, D "/twinembers-2.sav") == 0);
    assert(CtrSlots_Path(D, 3, p3, sizeof(p3)));
    assert(!CtrSlots_Path(D, 0, p3, sizeof(p3)) && !CtrSlots_Path(D, 6, p3, sizeof(p3)));
    assert(!CtrSlots_Path(D, 2, p3, 8));

    assert(CtrSlots_Active(D) == 1 && CtrSlots_Existing(D) == 0);
    assert(!CtrSlots_Info(p1, &info) && !info.exists);
    WriteSave(p1, "Ash", 12, 7, 16);
    assert(CtrSlots_Info(p1, &info) && info.valid && info.hasData);
    assert(strcmp(info.name, "Ash") == 0 && info.hours == 12 && info.minutes == 42);

    /* a copy goes only to a free name */
    assert(CtrSlots_Copy(p1, p2) && Same(p1, p2));
    assert(!CtrSlots_Copy(p1, p2));
    assert(CtrSlots_Existing(D) == 2);
    assert(CtrSlots_SetActive(D, 2) && CtrSlots_Active(D) == 2);
    assert(CtrSlots_SetActive(D, 3) && CtrSlots_Active(D) == 3);
    assert(!CtrSlots_SetActive(D, 9) && CtrSlots_Active(D) == 3);

    /* restore: the current save is kept */
    snprintf(bak, sizeof(bak), "%s.bak", p1);
    WriteSave(bak, "Red", 300, 5, 0);
    assert(CtrSlots_Restore(p1, bak) && Same(p1, bak));
    assert(CtrSlots_Info(p1, &info) && strcmp(info.name, "Red") == 0 && info.hours == 300);
    assert(CtrSlots_Restore(p1, p2));                          /* the second one goes to .before-restore-2 */
    {
        char a1[300], a2[300];
        snprintf(a1, sizeof(a1), "%s.before-restore-1", p1);
        snprintf(a2, sizeof(a2), "%s.before-restore-2", p1);
        assert(CtrSlots_Info(a1, &info) && strcmp(info.name, "Ash") == 0);
        assert(CtrSlots_Info(a2, &info) && strcmp(info.name, "Red") == 0);
        assert(Same(p1, p2));
    }

    /* a bad copy changes nothing */
    snprintf(big, sizeof(big), "%s.bad", p1);
    f = fopen(big, "wb");
    fwrite("short", 1, 5, f);
    fclose(f);
    assert(!CtrSlots_Restore(p2, big) && Same(p2, p1));
    assert(!CtrSlots_Restore(p2, D "/missing") && Same(p2, p1));
    assert(CtrSlots_Info(big, &info) && !info.valid);
    /* a path with no save yet just gets it */
    assert(CtrSlots_Restore(p3, bak) && Same(p3, bak));
    /* all nine asides taken: refused, the save stays */
    {
        int k;
        char a[300];
        for (k = 1; k <= 9; ++k)
        {
            snprintf(a, sizeof(a), "%s.before-restore-%d", p2, k);
            f = fopen(a, "wb");
            fclose(f);
        }
        assert(!CtrSlots_Restore(p2, bak) && Same(p2, p1));
    }
    assert(system("rm -rf " D) == 0);
    puts("slots_test ok");
    return 0;
}
