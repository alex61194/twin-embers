/* Sleep, battery and the notification LED: the part that needs no console (see 3ds_power.h). Original, alex61194 with AI assistance; MIT. */
#include <string.h>

#include "3ds_power.h"
#include "3ds_settings.h"

bool CtrPower_BatteryWarning(bool known, unsigned level, bool charging, bool wasWarning)
{
    if (!known || charging)
        return false;
    if (level <= CTR_BATTERY_LOW_LEVEL)
        return true;
    if (level > CTR_BATTERY_LOW_LEVEL + 1)
        return false;
    return wasWarning;              /* level 2: the warning stays as it was */
}

/* One pulse of brightness for each frame of the colour: 0 is out, 255 the LED at its brightest. */
static const uint8_t kShinyPulse[8] = {0, 40, 130, 255, 255, 130, 40, 0};
static const uint8_t kBatteryPulse[16] = {0, 20, 60, 110, 170, 220, 255, 255, 255, 220, 170, 110, 60, 20, 0, 0};

void CtrLed_OffPattern(CtrLedPattern *out)
{
    memset(out, 0, sizeof(*out));
    out->ticksPerFrame = 32;
}

bool CtrLed_Pattern(CtrLedEvent event, CtrLedPattern *out)
{
    CtrLed_OffPattern(out);
    switch (event)
    {
    case CTR_LED_SHINY:
        /* Gold (full red, two thirds of green), four pulses in 32 frames of 25 ticks: 1.6 s, blended from frame to frame. */
        out->ticksPerFrame = 25;
        out->transitionDelay = 25;
        out->lastFrameRepeats = 0xFF;           /* played once: 0xFF is "no loop", and the last frame is dark */
        for (unsigned i = 0; i < 32; ++i)
        {
            unsigned level = kShinyPulse[i % 8];

            out->red[i] = (uint8_t)level;
            out->green[i] = (uint8_t)(level * 2u / 3u);
        }
        return true;
    case CTR_LED_LOW_BATTERY:
        /* Red, two slow pulses in 32 frames of 32 ticks: 2 s. */
        out->ticksPerFrame = 32;
        out->transitionDelay = 32;
        out->lastFrameRepeats = 0xFF;
        for (unsigned i = 0; i < 32; ++i)
            out->red[i] = kBatteryPulse[i % 16];
        return true;
    default:
        return false;
    }
}

uint32_t CtrLed_DurationMs(CtrLedEvent event)
{
    switch (event)
    {
    case CTR_LED_SHINY: return 1600;
    case CTR_LED_LOW_BATTERY: return 2000;
    default: return 0;
    }
}

/* Times are 32-bit milliseconds that may wrap: a difference read as signed says which is later. */
static bool Reached(uint32_t now, uint32_t when)
{
    return (int32_t)(now - when) >= 0;
}

void CtrLed_Request(CtrLedState *state, CtrLedEvent event)
{
    if ((unsigned)event >= CTR_LED_EVENT_COUNT)
        return;
    /* The lower number is the more important: a shiny is not lost behind a low battery's pulse. */
    if (!state->wanted || event < state->want)
        state->want = event;
    state->wanted = true;
}

CtrLedAction CtrLed_Step(CtrLedState *state, uint32_t nowMs, bool enabled, CtrLedEvent *event)
{
    if (state->lit)
    {
        if (enabled && !Reached(nowMs, state->until))
            return CTR_LED_NONE;
        state->lit = false;
        if (!enabled)
            state->wanted = false;
        return CTR_LED_STOP;
    }
    if (!enabled)
    {
        state->wanted = false;
        return CTR_LED_NONE;
    }
    if (!state->wanted)
        return CTR_LED_NONE;
    if (state->started && !Reached(nowMs, state->readyAt))
        return CTR_LED_NONE;
    state->wanted = false;
    state->lit = true;
    state->showing = state->want;
    state->until = nowMs + CtrLed_DurationMs(state->showing);
    state->readyAt = nowMs + CTR_LED_GAP_MS;
    state->started = true;
    if (event != NULL)
        *event = state->showing;
    return CTR_LED_START;
}

/* --- The game side --- */

#define BATTERY_POLL_FRAMES 300u        /* about every five seconds */

static CtrLedState sLed;
static bool sOpen, sLedWorks, sWarning, sEdge;
static unsigned sFrames;
static uint32_t sNextBatteryPulse;

static void LedOff(void)
{
    CtrLedPattern off;

    CtrLed_OffPattern(&off);
    CtrPowerPlatform_LedSet(&off);
}

void CtrPower_Init(void)
{
    memset(&sLed, 0, sizeof(sLed));
    sWarning = sEdge = false;
    sFrames = 0;
    sNextBatteryPulse = 0;
    sOpen = CtrPowerPlatform_Open();
    sLedWorks = sOpen;
}

void CtrPower_Exit(void)
{
    if (!sOpen)
        return;
    if (sLed.lit)
        LedOff();
    sLed.lit = sLed.wanted = false;
    CtrPowerPlatform_Close();
    sOpen = sLedWorks = false;
    sWarning = false;
}

void CtrPower_Notify(CtrLedEvent event)
{
    if (sLedWorks)
        CtrLed_Request(&sLed, event);
}

void CtrPower_Frame(void)
{
    uint32_t now;
    CtrLedEvent event = CTR_LED_SHINY;

    if (!sOpen)
        return;
    now = CtrPowerPlatform_NowMs();
    if (sFrames++ % BATTERY_POLL_FRAMES == 0)
    {
        unsigned level = 5;
        bool charging = false;
        bool known = CtrPowerPlatform_Battery(&level, &charging);
        bool warning = CtrPower_BatteryWarning(known, level, charging, sWarning);

        if (warning && !sWarning)
        {
            sEdge = true;
            sNextBatteryPulse = now;
        }
        sWarning = warning;
    }
    if (sWarning && Reached(now, sNextBatteryPulse))
    {
        CtrPower_Notify(CTR_LED_LOW_BATTERY);
        sNextBatteryPulse = now + CTR_LED_BATTERY_EVERY_MS;
    }
    if (!sLedWorks)
        return;
    switch (CtrLed_Step(&sLed, now, CtrSettings_Led() != 0, &event))
    {
    case CTR_LED_START:
    {
        CtrLedPattern pattern;

        if (!CtrLed_Pattern(event, &pattern) || !CtrPowerPlatform_LedSet(&pattern))
        {
            sLedWorks = false;          /* the console refuses the LED: stop asking */
            sLed.lit = sLed.wanted = false;
        }
        break;
    }
    case CTR_LED_STOP:
        LedOff();
        break;
    default:
        break;
    }
}

void CtrPower_BeforeSleep(void)
{
    if (sOpen && sLed.lit)
        LedOff();
    sLed.lit = sLed.wanted = false;
}

bool CtrPower_LowBattery(void)
{
    return sWarning;
}

bool CtrPower_TakeLowBatteryEdge(void)
{
    bool edge = sEdge;

    sEdge = false;
    return edge;
}
