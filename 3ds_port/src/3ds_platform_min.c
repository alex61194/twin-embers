/* Small native services needed by the 2D compositor during diagnostics. */
#include <3ds.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "3ds_platform.h"
#include "3ds_perf.h"
#include "3ds_data_error_text.h"
#include "3ds_crash_report.h"

uint64_t CtrPerf_PlatformClock(void) { return svcGetSystemTick(); }

uint64_t CtrPlatform_Milliseconds(void)
{
    return svcGetSystemTick() / (SYSCLOCK_ARM11 / 1000);
}

#define CTR_LOG_PATH "sdmc:/3ds/twinembers/port.log"
#define CTR_LOG_PREV_PATH "sdmc:/3ds/twinembers/port-prev.log"
#define CTR_LOG_QUEUE_BYTES (64u * 1024u)
#define CTR_LOG_BATCH_NS 500000000LL

/*
 * port.log writer. Each line used to create both directories, open, append
 * and close port.log on the calling thread: ~70 ms of SD access per line on
 * the game thread, so every periodic stats line dropped several frames. Lines
 * are now formatted by the caller into a RAM queue, in call order, and a
 * lowest-priority thread appends them while the game waits for VBlank. The
 * writer keeps port.log open for the whole session (see LogAppendKept), and
 * each line starts with the session time, "[   s.mmm] ". The game
 * thread never waits for the writer: a line that does not fit in a full queue
 * is dropped and counted, and atexit drains the queue and appends one
 * "LOG dropped=N" line, so Fatal and normal exits keep every queued line.
 *
 * Diagnostics are opt-in. With none of sdmc:/3ds/twinembers/debug.txt,
 * log.sync, warp.trace or tm.trace present nothing is written and no thread
 * exists. Any of them enables the async logger; creating log.sync restores
 * the synchronous per-line writes for crash diagnosis before a fault. Each start
 * moves the previous port.log to port-prev.log.
 */
enum { LOG_UNINIT, LOG_OFF, LOG_SYNC, LOG_ASYNC };
static int sLogMode = LOG_UNINIT;
static bool sMoveTrace;
static LightLock sLogLock;
static LightEvent sLogWake;
static Thread sLogThread;
static volatile bool sLogStop;
static char sLogQueue[CTR_LOG_QUEUE_BYTES];
static size_t sLogQueued;
static unsigned sLogDropped;
static char sLogBatch[CTR_LOG_QUEUE_BYTES];
static CtrLogDeferredFormatter sDeferredFormatter;
static bool sWarpTrace;
static FILE *sLogFile;          /* the writer's own handle, open for the whole session */
static unsigned sLogBatches;
static uint64_t sLogStartMs;

static void LogAppend(const char *text, size_t length)
{
    FILE *file = fopen(CTR_LOG_PATH, "a");
    if (file == NULL) return;
    fwrite(text, 1, length, file);
    fclose(file);
}

/* An open, append and close per batch was still two lookups and a directory
 * update on the card every half second, and the game's own reads queue behind
 * them in the SD card's single file service (a 3.9 s pack read in battle in
 * the 0.2.8 Old 3DS port.log). The writer now opens port.log once and only
 * appends; every 20 batches (10 s) it is committed with fsync, so a crash
 * loses at most those seconds (log.sync still writes each line at once). */
#define CTR_LOG_COMMIT_BATCHES 20u

static void LogAppendKept(const char *text, size_t length)
{
    if (sLogFile == NULL) sLogFile = fopen(CTR_LOG_PATH, "a");
    if (sLogFile == NULL) return;
    fwrite(text, 1, length, sLogFile);
    fflush(sLogFile);
}

static void LogCommit(void)
{
    if (sLogFile != NULL) fsync(fileno(sLogFile));
}

static void LogWriteBatch(void)
{
    LightLock_Lock(&sLogLock);
    size_t length = sLogQueued;
    memcpy(sLogBatch, sLogQueue, length);
    sLogQueued = 0;
    LightLock_Unlock(&sLogLock);
    if (length) LogAppendKept(sLogBatch, length);
}

static void LogWriteDeferred(void)
{
    LightLock_Lock(&sLogLock);
    CtrLogDeferredFormatter formatter = sDeferredFormatter;
    LightLock_Unlock(&sLogLock);
    if (!formatter) return;
    size_t length;
    while ((length = formatter(sLogBatch, sizeof(sLogBatch))) != 0)
        LogAppendKept(sLogBatch, length);
}

static void LogThreadMain(void *arg)
{
    (void)arg;
    while (!sLogStop)
    {
        LightEvent_Wait(&sLogWake);
        /* Every write goes through the SD card's single file service, which the game's own reads and its save share:
         * one open, write and close per line (a PERF_SPIKE line is ~400 bytes, dozens a second) had the game wait
         * seconds on it (five 3.4 s frames, one of them a pack read, in the 0.2.6 Old 3DS port.log). The lines
         * are gathered for half a second and go in one write. */
        if (!sLogStop) svcSleepThread(CTR_LOG_BATCH_NS);
        LogWriteBatch();
        LogWriteDeferred();
        if (++sLogBatches % CTR_LOG_COMMIT_BATCHES == 0) LogCommit();
    }
}

static void LogShutdown(void)
{
    sLogStop = true;
    LightEvent_Signal(&sLogWake);
    threadJoin(sLogThread, U64_MAX);
    threadFree(sLogThread);
    LogWriteBatch();
    LogWriteDeferred();
    if (sLogDropped)
    {
        char summary[48];
        int length = snprintf(summary, sizeof(summary), "LOG dropped=%u\n", sLogDropped);
        if (length > 0) LogAppendKept(summary, (size_t)length);
    }
    if (sLogFile != NULL) fclose(sLogFile);
    sLogFile = NULL;
    /* Lines from later exit handlers go straight to SD. */
    sLogMode = LOG_SYNC;
}

static bool FileExists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) return false;
    fclose(file);
    return true;
}

#ifndef CTR_FORCE_OLD3DS
#define CTR_FORCE_OLD3DS 0
#endif
#define CTR_FORCE_OLD3DS_PATH "sdmc:/3ds/twinembers/force_old3ds"
static int sNew3ds = -1;
static bool sOld3dsForced;

static void ConsoleInit(void)
{
    bool isNew3ds = false;

    if (sNew3ds >= 0) return;
    if (R_FAILED(APT_CheckNew3DS(&isNew3ds))) isNew3ds = false;
    sOld3dsForced = isNew3ds && (CTR_FORCE_OLD3DS || FileExists(CTR_FORCE_OLD3DS_PATH));
    sNew3ds = isNew3ds && !sOld3dsForced;
}

bool CtrPlatform_IsNew3DS(void)
{
    ConsoleInit();
    return sNew3ds;
}

bool CtrPlatform_Old3DSForced(void)
{
    ConsoleInit();
    return sOld3dsForced;
}

static void LogInit(void)
{
    sLogMode = LOG_OFF;
    sLogStartMs = CtrPlatform_Milliseconds();
    sWarpTrace = FileExists("sdmc:/3ds/twinembers/warp.trace");
    sMoveTrace = FileExists("sdmc:/3ds/twinembers/tm.trace");
    bool sync = FileExists("sdmc:/3ds/twinembers/log.sync");
    if (!sWarpTrace && !sMoveTrace && !sync && !CTR_FORCE_OLD3DS && !FileExists("sdmc:/3ds/twinembers/debug.txt"))
        return;
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/twinembers", 0777);
    /* The previous session is kept as port-prev.log, so a crash is still on the card after the next start
     * (the log is appended to, and used to grow across sessions). A FAT rename needs the target gone. */
    if (FileExists(CTR_LOG_PATH))
    {
        remove(CTR_LOG_PREV_PATH);
        rename(CTR_LOG_PATH, CTR_LOG_PREV_PATH);
    }
    sLogMode = LOG_SYNC;
    if (sync) return;
    LightLock_Init(&sLogLock);
    LightEvent_Init(&sLogWake, RESET_ONESHOT);
    sLogThread = threadCreate(LogThreadMain, NULL, 16 * 1024, 0x3F, -2, false);
    if (sLogThread == NULL) return;
    atexit(LogShutdown);
    sLogMode = LOG_ASYNC;
}

bool CtrLog_SetDeferredFormatter(CtrLogDeferredFormatter formatter)
{
    if (sLogMode == LOG_UNINIT) LogInit();
    if (sLogMode != LOG_ASYNC || !formatter) return false;
    LightLock_Lock(&sLogLock);
    bool available = sDeferredFormatter == NULL;
    if (available) sDeferredFormatter = formatter;
    LightLock_Unlock(&sLogLock);
    return available;
}

void CtrLog_DeferredLock(void) { LightLock_Lock(&sLogLock); }
void CtrLog_DeferredUnlock(void) { LightLock_Unlock(&sLogLock); }
void CtrLog_WakeDeferred(void) { LightEvent_Signal(&sLogWake); }

void CtrLog_MoveTrace(const char *stage, unsigned step, uintptr_t cb2, uintptr_t vblank, uintptr_t hblank)
{
    static unsigned emitted, lastStep;
    static const char *lastStage;
    if (sLogMode == LOG_UNINIT) LogInit();
    if (!sMoveTrace || emitted >= 160) return;
    if (lastStage && !strcmp(stage, lastStage) && step == lastStep) return;
    lastStage = stage;
    lastStep = step;
    ++emitted;
    CtrLog_Write(CTR_LOG_GAME, "TM_TRACE stage=%s step=%u cb2=%08lx vblank=%08lx hblank=%08lx",
                 stage, step, (unsigned long)cb2, (unsigned long)vblank, (unsigned long)hblank);
}

void CtrLog_WarpTrace(const char *stage, unsigned step)
{
    static unsigned emitted;
    if (sLogMode == LOG_UNINIT) LogInit();
    /* A stuck map step must not grow an unlimited diagnostic log. */
    if (sWarpTrace && emitted < 2048)
    {
        ++emitted;
        CtrLog_Write(CTR_LOG_GAME, "WARP_TRACE stage=%s step=%u", stage, step);
    }
}

bool CtrLog_Enabled(void)
{
    if (sLogMode == LOG_UNINIT) LogInit();
    return sLogMode != LOG_OFF;
}

/* The last lines the game logged, kept in RAM for the crash report (crash.txt): every line while port.log is on, only the errors when
 * it is off (so a game that plays normally pays nothing for it). */
static CtrCrashRing sCrashRing;
static LightLock sCrashLock;
static char sBuildLabel[48];

void CtrPlatform_SetBuildLabel(const char *label)
{
    snprintf(sBuildLabel, sizeof(sBuildLabel), "%s", label ? label : "");
}

static void CrashKeep(const char *line)
{
    LightLock_Lock(&sCrashLock);
    CtrCrash_Push(&sCrashRing, line);
    LightLock_Unlock(&sCrashLock);
}

void CtrLog_Write(CtrLogCategory category, const char *format, ...)
{
    if (sLogMode == LOG_UNINIT) LogInit();
    if (sLogMode == LOG_OFF && category != CTR_LOG_ERROR) return;
    char stack[512];
    char *line = stack;
    va_list args;
    /* The session time first, so a stall can be set against the writer's batches and the other threads' lines. */
    uint64_t ms = CtrPlatform_Milliseconds() - sLogStartMs;
    int prefix = snprintf(stack, sizeof(stack), "[%6lu.%03u] ", (unsigned long)(ms / 1000u), (unsigned)(ms % 1000u));
    if (prefix < 0 || (size_t)prefix >= sizeof(stack)) return;
    va_start(args, format);
    int length = vsnprintf(stack + prefix, sizeof(stack) - 1 - (size_t)prefix, format, args);
    va_end(args);
    if (length < 0) return;
    if ((size_t)(prefix + length) >= sizeof(stack) - 1)
    {
        line = malloc((size_t)prefix + (size_t)length + 2);
        if (line == NULL) return;
        memcpy(line, stack, (size_t)prefix);
        va_start(args, format);
        vsnprintf(line + prefix, (size_t)length + 1, format, args);
        va_end(args);
    }
    length += prefix;
    line[length++] = '\n';
    line[length] = 0;
    CrashKeep(line);
    if (sLogMode == LOG_OFF)
    {
        if (line != stack) free(line);
        return;
    }
    if (sLogMode != LOG_ASYNC)
    {
        LogAppend(line, (size_t)length);
    }
    else
    {
        LightLock_Lock(&sLogLock);
        bool fits = (size_t)length <= CTR_LOG_QUEUE_BYTES - sLogQueued;
        if (fits)
        {
            memcpy(sLogQueue + sLogQueued, line, (size_t)length);
            sLogQueued += (size_t)length;
        }
        else
            ++sLogDropped;
        LightLock_Unlock(&sLogLock);
        LightEvent_Signal(&sLogWake);
    }
    if (line != stack) free(line);
}

static void PrintErrorRow(void *ctx, const char *text, size_t length)
{
    (void)ctx;
    printf("%.*s\n", (int)length, text);
}

/* The error screen: the bottom console taken back from the lower-screen UI (consoleInit
 * resets its format and buffering), the message word-wrapped, and the game held there
 * until A, so the reason is read instead of the app closing on its own. */
/* sdmc:/3ds/twinembers/crash.txt: what the screen says, the build and the last log lines (3ds_crash_report.h). Best effort: a card
 * that cannot be written leaves the screen as it was. True when the file is on the card. */
static bool WriteCrashReport(const char *heading, const char *title, const char *detail)
{
    static char text[4096];
    size_t length, written;
    FILE *file;

    (void)CtrLog_Enabled();             /* settles the session clock the uptime is read against */
    LightLock_Lock(&sCrashLock);
    length = CtrCrash_Format(text, sizeof(text), sBuildLabel, heading, title, detail, &sCrashRing,
                             (unsigned long)(CtrPlatform_Milliseconds() - sLogStartMs));
    LightLock_Unlock(&sCrashLock);
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/twinembers", 0777);
    file = fopen("sdmc:/3ds/twinembers/crash.txt", "wb");
    if (file == NULL)
        return false;
    written = fwrite(text, 1, length, file);
    return fclose(file) == 0 && written == length;
}

void CtrPlatform_ShowError(const char *heading, const char *title, const char *detail)
{
    bool saved = WriteCrashReport(heading, title, detail);

    consoleInit(GFX_BOTTOM, NULL);
    printf("\x1b[2J");
    CtrError_WrapText(heading, PrintErrorRow, NULL);
    CtrError_WrapText(title, PrintErrorRow, NULL);
    if (detail != NULL)
        CtrError_WrapText(detail, PrintErrorRow, NULL);
    if (saved)
        CtrError_WrapText("Report saved: /3ds/twinembers/crash.txt\nSend that file when you report this.", PrintErrorRow, NULL);
    CtrError_WrapText("Press A to exit.", PrintErrorRow, NULL);
    while (aptMainLoop())
    {
        hidScanInput();
        if (hidKeysDown() & KEY_A) break;
        gfxFlushBuffers();
        gspWaitForVBlank();
    }
    exit(1);
}

void CtrPlatform_Fatal(const char *reason)
{
    CtrLog_Write(CTR_LOG_ERROR, "fatal: %s", reason);
    CtrPlatform_ShowError("twinembers error", reason, NULL);
}
