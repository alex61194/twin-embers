#ifndef CTR_POWER_H
#define CTR_POWER_H

/* Sleep, battery and the notification LED.
 *
 * Closing the lid (or the HOME Menu) suspends the game inside aptMainLoop: the console itself keeps the whole game where it was, so
 * "pause on the lid" needs nothing here. What this adds: the save is written out before the console sleeps (CtrGameBridge's lifecycle
 * hook), a low battery is seen (the lower-left battery sign on the top screen, a red LED pulse, the save written out at once), and the
 * info LED flashes for a shiny Pokemon.
 *
 * This file and 3ds_power.c are plain C with no libctru (the battery rule, the LED patterns and the LED's timing, tested on a
 * computer); 3ds_power_platform.c is the part that asks the console (ptm:u for the battery, mcu::HWC for the LED). Both services are
 * optional: a console, a loader or an emulator that refuses either leaves that part quietly off. */

#include <stdbool.h>
#include <stdint.h>

/* The battery has 5 levels on the console (ptm:u, 0..5); 1 is the red sign of the HOME Menu. */
#define CTR_BATTERY_LOW_LEVEL 1u

/* The warning starts at a level of 1 or less, with the charger out, and ends at 3 or more or with the charger in. At 2 nothing
 * changes: a level that wavers between two does not make the sign flicker. `known` is false when the battery could not be read
 * (then the warning is off). */
bool CtrPower_BatteryWarning(bool known, unsigned level, bool charging, bool wasWarning);

/* What a pulse of the info LED is for. */
typedef enum {
    CTR_LED_SHINY,          /* a shiny Pokemon appeared: gold, four quick pulses */
    CTR_LED_LOW_BATTERY,    /* the battery is low: red, two slow pulses */
    CTR_LED_EVENT_COUNT
} CtrLedEvent;

/* The info LED's pattern as the console takes it (MCU register 0x2D): 32 frames of each colour, each held ticksPerFrame ticks
 * (512 ticks a second), blended into the next over transitionDelay ticks; lastFrameRepeats is the wait on the last frame before the
 * pattern loops, 0xFF for a pattern played once. */
typedef struct {
    uint8_t ticksPerFrame;
    uint8_t transitionDelay;
    uint8_t lastFrameRepeats;
    uint8_t red[32], green[32], blue[32];
} CtrLedPattern;

/* The pattern of an event; false for one that does not exist. */
bool CtrLed_Pattern(CtrLedEvent event, CtrLedPattern *out);
/* How long an event's pulses last before the LED is put out again (so that none stays on, however the console takes the loop byte): in milliseconds. */
uint32_t CtrLed_DurationMs(CtrLedEvent event);
/* All zero: the LED out. */
void CtrLed_OffPattern(CtrLedPattern *out);

/* The LED's timing, kept by the caller. Request says what is wanted; Step, called often with the time in milliseconds, says what to do. */
typedef enum { CTR_LED_NONE, CTR_LED_START, CTR_LED_STOP } CtrLedAction;
typedef struct {
    bool lit;                       /* a pattern is on */
    bool wanted;                    /* an event waits to be shown */
    CtrLedEvent want;
    CtrLedEvent showing;
    uint32_t until;                 /* when the showing pattern is put out */
    uint32_t readyAt;               /* no new pattern before this time */
    bool started;                   /* `until` and `readyAt` hold a time */
} CtrLedState;

/* A pulse is not shown again within this many ms of the last one's start (a shiny pair in a double battle, a low battery that lasts). */
#define CTR_LED_GAP_MS 4000u
/* The low battery's pulses come again this often while the warning lasts. */
#define CTR_LED_BATTERY_EVERY_MS 60000u

void CtrLed_Request(CtrLedState *state, CtrLedEvent event);
/* `enabled` is the LED option: off, nothing starts (and one showing is put out). The action to do, and the event for a START. */
CtrLedAction CtrLed_Step(CtrLedState *state, uint32_t nowMs, bool enabled, CtrLedEvent *event);

/* The game side. Init once, Exit at the end, Frame once a frame (it reads the battery a few times a minute and puts the LED out when
 * its time is over). Notify asks for a LED pulse (it is shown by the next Frame). BeforeSleep is called from the lifecycle hook when
 * the console sleeps or the HOME Menu opens: the LED is put out. */
void CtrPower_Init(void);
void CtrPower_Exit(void);
void CtrPower_Frame(void);
void CtrPower_Notify(CtrLedEvent event);
void CtrPower_BeforeSleep(void);
/* Whether the battery warning is on (the top screen's sign), and whether it has just come on since this was last asked (the save is
 * written out at that moment, and a later autosave can ask too). */
bool CtrPower_LowBattery(void);
bool CtrPower_TakeLowBatteryEdge(void);

/* The platform half: what Frame needs from the console. Each returns false when the service is not there. */
bool CtrPowerPlatform_Open(void);
void CtrPowerPlatform_Close(void);
bool CtrPowerPlatform_Battery(unsigned *level, bool *charging);
bool CtrPowerPlatform_LedSet(const CtrLedPattern *pattern);
uint32_t CtrPowerPlatform_NowMs(void);

#endif
