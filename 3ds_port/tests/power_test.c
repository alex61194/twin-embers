/* 3ds_power.c: the battery warning, the LED's patterns and timing, and the game side with a console that is faked here. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "3ds_power.h"
#include "3ds_settings.h"   /* built with CTR_SETTINGS_PATH "build/power_test.cfg" */

/* The console, faked. */
static bool sOpenOk = true, sBatteryOk = true, sLedOk = true, sCharging;
static unsigned sLevel = 5, sOpened, sClosed, sLedWrites, sBatteryReads;
static uint32_t sNow = 1000;
static CtrLedPattern sLast;

bool CtrPowerPlatform_Open(void) { ++sOpened; return sOpenOk; }
void CtrPowerPlatform_Close(void) { ++sClosed; }
bool CtrPowerPlatform_Battery(unsigned *level, bool *charging)
{
    ++sBatteryReads;
    if (!sBatteryOk) return false;
    *level = sLevel;
    *charging = sCharging;
    return true;
}
bool CtrPowerPlatform_LedSet(const CtrLedPattern *pattern)
{
    if (!sLedOk) return false;
    ++sLedWrites;
    sLast = *pattern;
    return true;
}
uint32_t CtrPowerPlatform_NowMs(void) { return sNow; }

static bool Dark(const CtrLedPattern *p)
{
    for (int i = 0; i < 32; ++i)
        if (p->red[i] || p->green[i] || p->blue[i]) return false;
    return true;
}

static void Frames(unsigned n, uint32_t msEach)
{
    while (n--) { sNow += msEach; CtrPower_Frame(); }
}

int main(void)
{
    remove(CTR_SETTINGS_PATH);

    /* The battery warning: on at level 1 or less with no charger, off at 3 or more or charging, and level 2 keeps what was. */
    assert(!CtrPower_BatteryWarning(false, 0, false, true));            /* unknown: no warning */
    assert(CtrPower_BatteryWarning(true, 1, false, false) && CtrPower_BatteryWarning(true, 0, false, false));
    assert(!CtrPower_BatteryWarning(true, 1, true, true));              /* charging */
    assert(CtrPower_BatteryWarning(true, 2, false, true) && !CtrPower_BatteryWarning(true, 2, false, false));
    assert(!CtrPower_BatteryWarning(true, 3, false, true) && !CtrPower_BatteryWarning(true, 5, false, false));

    /* The patterns: gold for a shiny, red for a low battery, both inside the console's limits, none for an unknown event. */
    {
        CtrLedPattern p;
        unsigned peak = 0, greenPeak = 0;

        assert(CtrLed_Pattern(CTR_LED_SHINY, &p) && p.ticksPerFrame == 25 && p.transitionDelay == 25 && p.lastFrameRepeats == 0xFF && p.red[31] == 0);
        for (int i = 0; i < 32; ++i)
        {
            if (p.red[i] > peak) peak = p.red[i];
            if (p.green[i] > greenPeak) greenPeak = p.green[i];
            assert(p.blue[i] == 0 && p.green[i] <= p.red[i]);
        }
        assert(peak == 255 && greenPeak == 170);                        /* gold */
        assert(p.red[0] == 0 && p.red[8] == 0 && p.red[3] == 255 && p.red[11] == 255);   /* four pulses of eight frames */
        assert(32u * p.ticksPerFrame * 1000u / 512u >= CtrLed_DurationMs(CTR_LED_SHINY) - 100u);
        assert(CtrLed_Pattern(CTR_LED_LOW_BATTERY, &p) && p.ticksPerFrame == 32 && p.lastFrameRepeats == 0xFF && p.red[31] == 0);
        for (int i = 0; i < 32; ++i)
            assert(p.green[i] == 0 && p.blue[i] == 0);
        assert(p.red[6] == 255 && p.red[22] == 255 && p.red[0] == 0 && p.red[15] == 0);  /* two pulses of sixteen */
        assert(!CtrLed_Pattern(CTR_LED_EVENT_COUNT, &p) && Dark(&p));
        CtrLed_OffPattern(&p);
        assert(Dark(&p) && p.ticksPerFrame != 0);                       /* the console wants a frame time that is not zero */
    }

    /* The timing: a pulse starts, is put out when its time is over, and another waits for the gap. */
    {
        CtrLedState s;
        CtrLedEvent ev = CTR_LED_LOW_BATTERY;

        memset(&s, 0, sizeof(s));
        assert(CtrLed_Step(&s, 100, true, &ev) == CTR_LED_NONE);        /* nothing wanted */
        CtrLed_Request(&s, CTR_LED_LOW_BATTERY);
        CtrLed_Request(&s, CTR_LED_SHINY);                              /* the shiny is the more important one */
        assert(CtrLed_Step(&s, 100, false, &ev) == CTR_LED_NONE && !s.wanted);   /* option off: dropped */
        CtrLed_Request(&s, CTR_LED_LOW_BATTERY);
        CtrLed_Request(&s, CTR_LED_SHINY);
        assert(CtrLed_Step(&s, 100, true, &ev) == CTR_LED_START && ev == CTR_LED_SHINY && s.lit);
        assert(CtrLed_Step(&s, 1000, true, &ev) == CTR_LED_NONE);       /* still lit */
        assert(CtrLed_Step(&s, 100 + CtrLed_DurationMs(CTR_LED_SHINY) - 1, true, &ev) == CTR_LED_NONE);
        assert(CtrLed_Step(&s, 100 + CtrLed_DurationMs(CTR_LED_SHINY), true, &ev) == CTR_LED_STOP && !s.lit);
        CtrLed_Request(&s, CTR_LED_SHINY);
        assert(CtrLed_Step(&s, 100 + CtrLed_DurationMs(CTR_LED_SHINY) + 1, true, &ev) == CTR_LED_NONE && s.wanted);   /* inside the gap */
        assert(CtrLed_Step(&s, 100 + CTR_LED_GAP_MS, true, &ev) == CTR_LED_START);
        /* The option turned off while lit: put out. */
        assert(CtrLed_Step(&s, 100 + CTR_LED_GAP_MS + 5, false, &ev) == CTR_LED_STOP && !s.lit);
        /* The millisecond clock wrapping round does not stall it. */
        memset(&s, 0, sizeof(s));
        CtrLed_Request(&s, CTR_LED_SHINY);
        assert(CtrLed_Step(&s, 0xFFFFFF00u, true, &ev) == CTR_LED_START);
        assert(CtrLed_Step(&s, 0xFFFFFF00u + 1000u, true, &ev) == CTR_LED_NONE);
        assert(CtrLed_Step(&s, 0xFFFFFF00u + 1700u, true, &ev) == CTR_LED_STOP);      /* 0x5A4 after the wrap */
        CtrLed_Request(&s, (CtrLedEvent)77);                            /* an event that does not exist is not wanted */
        assert(!s.wanted);
    }

    /* The game side. A console that refuses both services leaves everything quiet. */
    sOpenOk = false;
    CtrPower_Init();
    CtrPower_Notify(CTR_LED_SHINY);
    Frames(5, 16);
    assert(!CtrPower_LowBattery() && sLedWrites == 0 && sBatteryReads == 0);
    CtrPower_Exit();
    assert(sClosed == 0);                                               /* it was never opened */
    sOpenOk = true;

    /* A shiny flashes the LED for its time and puts it out; the option keeps it dark. */
    CtrPower_Init();
    CtrPower_Frame();
    assert(sLedWrites == 0 && sBatteryReads == 1 && !CtrPower_LowBattery());
    CtrPower_Notify(CTR_LED_SHINY);
    Frames(1, 16);
    assert(sLedWrites == 1 && !Dark(&sLast) && sLast.ticksPerFrame == 25);
    Frames(50, 16);                                                     /* 800 ms */
    assert(sLedWrites == 1);
    Frames(60, 16);                                                     /* past 1600 ms */
    assert(sLedWrites == 2 && Dark(&sLast));
    CtrSettings_SetLed(0);
    CtrPower_Notify(CTR_LED_SHINY);
    Frames(10, 16);
    assert(sLedWrites == 2);                                            /* dark by choice */
    CtrSettings_SetLed(1);

    /* A low battery: the warning comes on at the next read (every 300 frames), once as an edge, with a red pulse that comes back each minute. */
    CtrPower_Exit();
    CtrPower_Init();
    CtrPower_Frame();                                                   /* frame 0 reads the full battery */
    sLevel = 1;
    Frames(299, 16);
    assert(!CtrPower_LowBattery());                                     /* not read yet */
    Frames(1, 16);
    assert(CtrPower_LowBattery() && CtrPower_TakeLowBatteryEdge() && !CtrPower_TakeLowBatteryEdge());
    {
        unsigned writes;

        assert(sLast.green[6] == 0 && sLast.red[6] == 255);             /* the red pulse started with the warning */
        Frames(200, 16);                                                /* 3.2 s: put out */
        assert(Dark(&sLast));
        writes = sLedWrites;
        Frames(300, 16);                                                /* 4.8 s more: a minute has not passed */
        assert(sLedWrites == writes);
        sNow += 61000;
        Frames(2, 16);
        assert(sLedWrites > writes && !CtrPower_TakeLowBatteryEdge());  /* pulsed again, no new edge */
    }
    /* The charger in, and the warning is gone at the next read. */
    sCharging = true;
    Frames(300, 16);
    assert(!CtrPower_LowBattery());
    sCharging = false;
    sLevel = 5;

    /* Sleep puts the LED out at once. */
    CtrPower_Notify(CTR_LED_SHINY);
    Frames(200, 16);                                                    /* a shiny after the gap */
    sNow += 5000;
    CtrPower_Notify(CTR_LED_SHINY);
    Frames(2, 16);
    assert(!Dark(&sLast));
    CtrPower_BeforeSleep();
    assert(Dark(&sLast));

    /* A console that refuses the LED: one try and no more. */
    sLedOk = false;
    sNow += 5000;
    CtrPower_Notify(CTR_LED_SHINY);
    Frames(2, 16);
    sLedOk = true;
    {
        unsigned writes = sLedWrites;

        sNow += 5000;
        CtrPower_Notify(CTR_LED_SHINY);
        Frames(5, 16);
        assert(sLedWrites == writes);
    }

    /* Exit puts a lit LED out and closes the services; an unknown battery is no warning. */
    CtrPower_Exit();
    assert(sClosed == 2);
    sBatteryOk = false;
    sLevel = 0;
    CtrPower_Init();
    CtrPower_Frame();
    assert(!CtrPower_LowBattery());
    CtrPower_Exit();

    puts("power_test ok");
    return 0;
}
