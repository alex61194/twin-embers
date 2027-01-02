/* The console's side of 3ds_power.h: the battery (ptm:u) and the info LED (mcu::HWC). Original, alex61194 with AI assistance; MIT.
 *
 * Both services are opened when the game starts and each may be refused (a loader without the permission, an emulator): the
 * half that is refused is simply off. */
#include <3ds.h>
#include <string.h>

#include "3ds_log.h"
#include "3ds_power.h"

/* The LED's register and what is written to it: four timing bytes and 32 samples of each colour. Written as bytes, because libctru
 * 2.7.0 (the version the CI pins) and the newer ones give the structure of MCUHWC_SetInfoLedPattern different names. */
#define CTR_MCU_REG_INFO_LED 0x2D

static bool sPtm, sMcu;

bool CtrPowerPlatform_Open(void)
{
    Result ptm = ptmuInit();

    sPtm = R_SUCCEEDED(ptm);
    Result mcu = mcuHwcInit();

    sMcu = R_SUCCEEDED(mcu);
    CtrLog_Write(CTR_LOG_BOOT, "power: battery %s (0x%08lx), LED %s (0x%08lx)", sPtm ? "ok" : "off", (unsigned long)ptm, sMcu ? "ok" : "off",
                 (unsigned long)mcu);
    return sPtm || sMcu;
}

void CtrPowerPlatform_Close(void)
{
    if (sMcu)
        mcuHwcExit();
    if (sPtm)
        ptmuExit();
    sPtm = sMcu = false;
}

bool CtrPowerPlatform_Battery(unsigned *level, bool *charging)
{
    u8 l = 0, c = 0;

    if (!sPtm || R_FAILED(PTMU_GetBatteryLevel(&l)) || R_FAILED(PTMU_GetBatteryChargeState(&c)))
        return false;
    *level = l;
    *charging = c != 0;
    return true;
}

bool CtrPowerPlatform_LedSet(const CtrLedPattern *pattern)
{
    uint8_t reg[4 + 3 * 32];

    if (!sMcu)
        return false;
    reg[0] = pattern->ticksPerFrame ? pattern->ticksPerFrame : 1;
    reg[1] = pattern->transitionDelay;
    reg[2] = pattern->lastFrameRepeats;
    reg[3] = 0;
    memcpy(reg + 4, pattern->red, 32);
    memcpy(reg + 36, pattern->green, 32);
    memcpy(reg + 68, pattern->blue, 32);
    if (R_FAILED(MCUHWC_WriteRegister(CTR_MCU_REG_INFO_LED, reg, sizeof(reg))))
    {
        CtrLog_Write(CTR_LOG_ERROR, "power: the LED refused a pattern");
        return false;
    }
    return true;
}

uint32_t CtrPowerPlatform_NowMs(void)
{
    return (uint32_t)osGetTime();
}
