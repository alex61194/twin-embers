#ifndef CTR_PLATFORM_H
#define CTR_PLATFORM_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "3ds_log.h"
#include "3ds_input.h"

/* SDK-free boundary: game translation units never include libctru headers. */
typedef struct {
    float frameMs, workMs, peakWorkMs;
    /* Of the last frame: the game up to its VBlank wait, then audio and the
     * VBlank handler. What remains of workMs is the present. */
    float gameMs, vblankMs;
    uint32_t slowFrames;
} CtrTiming;

typedef struct
{
    void (*vblank)(void);
    void (*videoPresent)(void);
    void (*audioFrame)(void);
    void (*reset)(void);
    void (*shutdown)(void);
} CtrPlatformHooks;

bool CtrPlatform_Init(void);
void CtrPlatform_Shutdown(void);
bool CtrPlatform_BeginFrame(void);
void CtrPlatform_EndFrame(void);
void CtrPlatform_SetHooks(const CtrPlatformHooks *hooks);
void CtrPlatform_RequestReset(void);
void CtrPlatform_RequestExit(void);
/* The build's label (its version), for the crash report the error screen saves. */
void CtrPlatform_SetBuildLabel(const char *label);
void CtrPlatform_Fatal(const char *reason) __attribute__((noreturn));
void CtrPlatform_ShowDataError(const char *title, const char *detail) __attribute__((noreturn));
/* Error screen on the bottom console until A, then exit(1). detail may be NULL. */
void CtrPlatform_ShowError(const char *heading, const char *title, const char *detail) __attribute__((noreturn));
/* The console as the game plays it: false on an Old 3DS, and also on a New 3DS
 * told to act as one (built with CTR_FORCE_OLD3DS=1, or with the file
 * sdmc:/3ds/twinembers/force_old3ds on the card), to measure Old 3DS speed. */
bool CtrPlatform_IsNew3DS(void);
/* True when a New 3DS is acting as an Old 3DS. */
bool CtrPlatform_Old3DSForced(void);
uint64_t CtrPlatform_Milliseconds(void);
/* Raw ARM11 ticks, for game translation units that cannot include libctru. */
uint64_t CtrPlatform_Ticks(void);
float CtrPlatform_TickMs(uint64_t ticks);
uint64_t CtrPlatform_FrameCount(void);
const CtrTiming *CtrPlatform_GetTiming(void);
void CtrPlatform_Diagnostic(uint32_t gameFrames, uint32_t aPresses, uint32_t checks);
void CtrPlatform_ReportMemory(const char *stage);

bool CtrFs_Init(void);
void CtrFs_Shutdown(void);
FILE *CtrFs_OpenAsset(const char *relativePath);
FILE *CtrFs_OpenData(const char *relativePath, const char *mode);

void CtrGame_Init(void);
void CtrGame_Frame(void);
void CtrGame_VBlank(void);
uint32_t CtrGame_Frames(void);
uint32_t CtrGame_APresses(void);
uint32_t CtrGame_Checks(void);

/* C identifiers cannot start with '3'. Logs retain the plan's 3DS_STUB tag. */
#define CTR_STUB(id, message) CtrLog_Write(CTR_LOG_GAME, "[3DS_STUB] %s: %s", id, message)
#define CTR_UNIMPLEMENTED(id) CtrPlatform_Fatal("[3DS_UNIMPLEMENTED] " id)

#endif
