/* ACHIEVEMENTS: the goals, what reaches them, and that the settings keep the bits (only ever adding). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "3ds_achievements.h"
#include "3ds_settings.h"

int main(void)
{
    uint32_t values[CTR_ACHV_VALUES] = {0};
    uint32_t mask;

    /* every goal counts a number that exists and a threshold above zero, and no two goals are the same */
    for (int i = 0; i < CTR_ACHV_COUNT; ++i) {
        assert(kCtrAchv[i].value < CTR_ACHV_VALUES && kCtrAchv[i].goal > 0);
        for (int j = i + 1; j < CTR_ACHV_COUNT; ++j)
            assert(kCtrAchv[i].value != kCtrAchv[j].value || kCtrAchv[i].goal != kCtrAchv[j].goal);
    }
    assert(CTR_ACHV_COUNT <= 32 && CTR_ACHV_COUNT <= 3 * CTR_ACHV_PER_PAGE);

    assert(CtrAchv_Reached(values) == 0 && CtrAchv_Count(0) == 0);
    values[CTR_ACHV_STEPS] = 9999;
    assert(CtrAchv_Reached(values) == 0);
    values[CTR_ACHV_STEPS] = 10000;                     /* at the threshold counts */
    mask = CtrAchv_Reached(values);
    assert(mask == 1u && CtrAchv_Count(mask) == 1);
    values[CTR_ACHV_STEPS] = 100000;
    values[CTR_ACHV_BADGES] = 8;
    mask = CtrAchv_Reached(values);
    assert(CtrAchv_Count(mask) == 2 + 3);               /* both step goals and the three badge goals */
    for (int i = 0; i < CTR_ACHV_VALUES; ++i)
        values[i] = 0xFFFFFFFFu;
    assert(CtrAchv_Count(CtrAchv_Reached(values)) == CTR_ACHV_COUNT);

    /* the settings: bits are added, never taken away, and come back after a reload */
    remove("build/achievements_test.cfg");
    assert(CtrSettings_Achievements() == 0);
    CtrSettings_UnlockAchievements(0x5);
    CtrSettings_UnlockAchievements(0x2);
    CtrSettings_UnlockAchievements(0);
    assert(CtrSettings_Achievements() == 0x7);
    CtrSettings_UnlockAchievements(0x1);
    assert(CtrSettings_Achievements() == 0x7);
    {
        FILE *f = fopen("build/achievements_test.cfg", "rb");
        char text[256] = {0};

        assert(f && fread(text, 1, sizeof(text) - 1, f) > 0);
        fclose(f);
        assert(strstr(text, "achv=7\n"));
    }
    puts("PASS achievements");
    return 0;
}
