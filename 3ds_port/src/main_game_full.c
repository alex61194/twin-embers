/* ARM11 entry point for the real FireRed game image (data pack).
 *
 * Unlike the probe main, this boots the pack-backed executable: the NOBITS game
 * tables are filled from the pack (src/3ds_rex.c) before AgbMain() runs. Stage
 * logging goes once to sdmc:/3ds/twinembers/port.log (never per frame).
 */
#include <3ds.h>
#include <malloc.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "3ds_audio.h"
#include "3ds_assets.h"
#include "3ds_bottom.h"
#include "3ds_data.h"
#include "3ds_dma.h"
#include "3ds_flash.h"
#include "3ds_slots.h"
#include "3ds_slots_ui.h"
#include "3ds_forwarder.h"
#include "3ds_input.h"
#include "3ds_poketouch_options.h"
#include "3ds_log.h"
#include "3ds_platform.h"
#include "3ds_rex.h"
#include "3ds_video.h"
#include "3ds_wl_crypto.h"
#include "3ds_wl_glue.h"
#include "3ds_settings.h"
#include "3ds_lang.h"
#include "gba_shadow.h"
#include "3ds_perf.h"
#include "git_version.h"

/* BUGFIX corrections to tables that now arrive unmodified from the pack. */
extern void CtrPokemon_ApplyBugfixes(void);

extern void AgbMain(void);
extern void CtrGameBridge_StartWatchdog(void);
extern void CtrGameBridge_StopWatchdog(void);

/*
 * The game leaves through exit() from its VBlank wait (HOME menu close,
 * fatal errors), never through the end of main. libctru then unmaps the
 * heap, where the watchdog's and the GSP event thread's stacks live; a GSP
 * event arriving after that faults on the missing stack (Luma data abort in
 * gspEventThreadMain). Every exit therefore stops those threads first.
 */
static void ShutdownPlatform(void)
{
    static bool done;
    if (done) return;
    done = true;
    CtrLog_Write(CTR_LOG_BOOT, "exit: watchdog");
    CtrGameBridge_StopWatchdog();
    CtrLog_Write(CTR_LOG_BOOT, "exit: video");
    CtrVideo_Shutdown();
    CtrLog_Write(CTR_LOG_BOOT, "exit: gfx");
    gfxExit();
    CtrLog_Write(CTR_LOG_BOOT, "exit: platform done");
}

/* Each exit step is logged before and after, so a hang on the way out shows
 * as the last line of port.log (use log.sync to keep it). */
#define TRACED_EXIT(name, call) \
    static void name(void) \
    { \
        CtrLog_Write(CTR_LOG_BOOT, "exit: " #name); \
        call; \
        CtrLog_Write(CTR_LOG_BOOT, "exit: " #name " done"); \
    }
TRACED_EXIT(ExitData, CtrData_Shutdown())
void CtrPokeTouch_Shutdown(void);
TRACED_EXIT(ExitAssets, CtrAssets_Shutdown())
TRACED_EXIT(ExitPokeTouch, CtrPokeTouch_Shutdown())
TRACED_EXIT(ExitAudio, CtrAudio_Shutdown())
TRACED_EXIT(ExitWireless, CtrWl_Shutdown())
TRACED_EXIT(ExitSockets, (CtrWl_Shutdown(), socExit()))   /* atexit runs this before ExitWireless: the socket is closed before the soc service goes (close() on it afterwards crashed) */

/* The OPTIONS screen's MULTIPLAYER and ONLINE ROOM rows: the radio takes them from the next session on. */
static void LocalPlayChanged(int local)
{
    CtrWl_SetLocal(local != 0);
    CtrWl_SetPrivateRoom(CtrSettings_PrivateRoom() ? CtrSettings_RoomCode() : NULL);
}

/* Consoles link when they run the same release in the same language: that is what the link layer sends raw structures of. The optional
 * pictures a player chose (looks, HD scenes) are not in it. */
#if CTR_LANG_DE
#define CTR_LINK_LANG "de"
#elif CTR_LANG_ES
#define CTR_LINK_LANG "es"
#elif CTR_LANG_FR
#define CTR_LINK_LANG "fr"
#else
#define CTR_LINK_LANG "en"
#endif
/* Leaving through the HOME Menu (aptMainLoop) is exit(0) from the VBlank bridge:
 * whatever is still pending reaches the card before the process ends. */
TRACED_EXIT(ExitFlash, CtrFlash_Close())

/*
 * Soft reset: A+B+START+SELECT, and the game's own DoSoftReset (after the save
 * is cleared, a failed save and the like). The GBA clears its RAM and starts
 * the game again; quitting and starting the 3DSX again took seconds. Here the
 * game's variables (the game_ram section, tools/game_ram_ld.py) go back to how
 * they were as AgbMain first started, and AgbMain is entered again: its own
 * start-up clears the emulated hardware (RegisterRamReset). Kept as they are:
 * the save (the port's flash image), the data the port loaded from the pack,
 * and the port itself.
 */
extern char __ctr_game_ram[], __ctr_game_ram_end[];
extern void (*gCtrSoftReset)(void);
static char *sGameAtStart;
static jmp_buf sAgbMainEntry;
static unsigned sResets;

static size_t GameRamBytes(void) { return (size_t)(__ctr_game_ram_end - __ctr_game_ram); }

static void BindVideo(void)
{
    CtrVideo_Bind((CtrVideoMemory){
        .vram = gGbaShadow.vram,
        .palette = (const uint16_t *)gGbaShadow.pltt,
        .oam = (const uint16_t *)gGbaShadow.oam,
        .regs = (const uint16_t *)gGbaShadow.regs,
    });
}

static void SoftResetGame(void)
{
    /* Whatever the game wrote reaches the card first, as on a quit. */
    if (!CtrFlash_Flush())
        CtrLog_Write(CTR_LOG_FS, "soft reset: the save could not be flushed");
    /* The sound worker mixes from the game's variables: not while they change. */
    CtrAudio_LockSound();
    memcpy(__ctr_game_ram, sGameAtStart, GameRamBytes());
    CtrDma_Reset();
    CtrAudio_ResetPsg();
    CtrAudio_UnlockSound();
    CtrAudio_ResetCatchUp();
    /* The chord is still held: the game reads the keys the next frame scans,
     * so it resets again each frame until they are let go, like the GBA. */
    GbaShadow_SetHeldKeys(0);
    BindVideo();
    ++sResets;
    longjmp(sAgbMainEntry, 1);
}

static void KeepGameAtStart(void)
{
    sGameAtStart = malloc(GameRamBytes());
    if (sGameAtStart == NULL)
    {
        CtrLog_Write(CTR_LOG_GAME, "soft reset unavailable (no memory): it quits instead");
        return;
    }
    memcpy(sGameAtStart, __ctr_game_ram, GameRamBytes());
    gCtrSoftReset = SoftResetGame;
    CtrLog_Write(CTR_LOG_GAME, "soft reset ready: game RAM %lu KiB",
                 (unsigned long)(GameRamBytes() >> 10));
}

/* Started by the HOME Menu forwarder (3ds_port/forwarder, 3ds_forwarder.h): it
 * made its own title Luma3DS's 3DSX title and passed the previous one. Put that
 * back first, so the forwarder runs its own code next time and the usual
 * Homebrew Launcher entry keeps working; Luma applies the selected title when
 * this process exits. Without the forwarder's argument nothing is written. */
extern int __system_argc;
extern char **__system_argv;

static uint64_t RestoreLumaHbldrTitle(void)
{
    uint64_t tid = CtrForwarder_RestoreTid(__system_argc, __system_argv);
    s64 luma;

    if (tid == 0 || R_FAILED(svcGetSystemInfo(&luma, 0x10000, 0)))
        return 0;
    *(volatile uint64_t *)(OS_SHAREDCFG_VADDR + CTR_FORWARDER_LUMA_SELECTED_TID_OFFSET) = tid;
    return tid;
}

int main(void)
{
    uint64_t restoredTid = RestoreLumaHbldrTitle();

    /* New 3DS: the application core at 804 MHz with its L2 cache. Ignored by
     * an Old 3DS. Frame pacing stays on the VBlank, so only headroom grows.
     * A New 3DS acting as an Old 3DS asks for 268 MHz without L2 instead. */
    osSetSpeedupEnable(CtrPlatform_IsNew3DS());
    CtrLog_Write(CTR_LOG_BOOT, "native main reached");
    CtrLog_Write(CTR_LOG_BOOT, "FireRed3DS %s git=%s dirty=%u AgbMain=%p",
                 CTR_BUILD_LABEL, CTR_BUILD_GIT, CTR_BUILD_DIRTY, (void *)AgbMain);
    {
        bool isNew3ds = CtrPlatform_IsNew3DS();
        CtrLog_Write(CTR_LOG_BOOT, "console: %s", isNew3ds ? "New 3DS, 804 MHz + L2 requested"
                     : CtrPlatform_Old3DSForced() ? "New 3DS acting as Old 3DS (forced: 268 MHz, no L2, no core 2)"
                     : "Old 3DS");
        if (restoredTid != 0)
            CtrLog_Write(CTR_LOG_BOOT, "started by the HOME Menu forwarder; Luma 3DSX title %016llX restored",
                         (unsigned long long)restoredTid);
    }
    GbaShadow_Reset();
    CtrDma_Reset();
    CtrInput_Clear();
    CtrLog_Write(CTR_LOG_BOOT, "shadow memory initialized");
    gfxInitDefault();
    atexit(ShutdownPlatform);
    consoleInit(GFX_BOTTOM, NULL);
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/twinembers", 0777);
    CtrOptions_EmbersInit(CtrPlatform_IsNew3DS());     /* the saved choice, else HIGH on a New 3DS and LOW on an Old one */
    CtrLog_Write(CTR_LOG_BOOT, "embers: %s", !CtrOptions_Embers() ? "OFF" : CtrOptions_EmbersLow() ? "LOW" : "HIGH");
    if (!CtrVideo_Init())
        CtrPlatform_Fatal("FireRed compositor init failed");
    BindVideo();
    CtrVideo_SetBuildLabel(CTR_BUILD_LABEL);
    CtrPlatform_SetBuildLabel(CTR_BUILD_LABEL);
    CtrLog_Write(CTR_LOG_VIDEO, "video initialized");
    /* Bottom UI takes the bottom screen after boot logs; console stays as
     * fallback when bottom is disabled or fails. First FIELD redraw overwrites
     * the console framebuffer. */
    CtrBottom_Init();
    {
        Result romfs = romfsInit();

        CtrData_SetRomfsResult(R_FAILED(romfs) ? (unsigned long)romfs : 0);
    }
    if (!CtrData_Init())
        CtrPlatform_ShowDataError(CtrData_ErrorTitle(), CtrData_ErrorDetail());
    atexit(ExitData);
    if (!CtrRex_Init((uintptr_t)AgbMain))
        CtrPlatform_ShowDataError("The game data could not be loaded.",
                                 "The data pack does not match this engine.\nRun the builder again.");
    CtrPokemon_ApplyBugfixes();
    if (!CtrAssets_Init((uintptr_t)AgbMain))
        CtrPlatform_ShowDataError("FireRed graphics could not be loaded.",
                                 "The fonts/UI data does not match this engine. Rebuild the data pack.");
    atexit(ExitAssets);
    atexit(ExitPokeTouch);          /* runs before the two above: the HOME map worker reads the pack */
    /* The save, now that the pack is open: the slots' screen is drawn with the game's own font. */
    {
        /* Slot 1 is the save the port always had; the others sit beside it (3ds_slots.h). */
        static const char kDir[] = "sdmc:/3ds/twinembers";
        char savePath[256], backupPath[280];
        int slot = CtrSlotsUi_Choose(kDir);

        if (!CtrSlots_Path(kDir, slot, savePath, sizeof(savePath))
            || snprintf(backupPath, sizeof(backupPath), "%s.bak", savePath) >= (int)sizeof(backupPath))
            CtrPlatform_Fatal("Twin Embers save path is too long.");
        CtrLog_Write(CTR_LOG_FS, "save slot %d: %s", slot, savePath);
        if (!(slot == 1 ? CtrFlash_InitMigrating(savePath, "sdmc:/3ds/pokefirered/twinembers.sav",
                                                  "sdmc:/3ds/pokefirered/firered.sav")
                        : CtrFlash_Init(savePath))
            && !CtrFlash_InitFromBackup(savePath, backupPath))
            CtrPlatform_Fatal("Twin Embers save could not be opened or migrated. Original saves preserved; check SD space and permissions.");
        CtrLog_Write(CTR_LOG_FS, "flash initialized");
        atexit(ExitFlash);
        /* The save as it was at this start, kept beside it for a card or a build that fails later. */
        CtrFlash_Backup(backupPath);
    }
    CtrAssets_StartWarmup();
    /* Audio is optional: without DSP firmware the game runs silently. The
     * VBlank bridge leaves through exit(0), so shutdown is also atexit. */
    CtrAudio_Init();
    atexit(ExitAudio);
    CtrGameBridge_StartWatchdog();
    {
        static const char kLinkId[] = "TwinEmbers link v2|" CTR_BUILD_LABEL "|" CTR_LINK_LANG;
        uint8_t digest[32];

        WlSha256(kLinkId, sizeof(kLinkId) - 1, digest);
        CtrWl_Setup(digest, (uint32_t)osGetTime() ^ (uint32_t)svcGetSystemTick());
        atexit(ExitWireless);
    }
    /* Internet play: the relay built in (CTR_WL_DEFAULT_RELAY, "host:port", empty for none) and its public room, or a file
     * `sdmc:/3ds/twinembers/online.cfg` with `relay=host[:port]` and `code=...` lines for another relay or a private room
     * (docs/WL-RELAY-PROTOCOL.md). The MULTIPLAYER option picks between it and the local radio; without sockets the console stays on the
     * local radio. */
    LocalPlayChanged(CtrSettings_LocalPlay());     /* MULTIPLAYER and ONLINE ROOM as they were left */
    CtrOptions_SetLocalPlayHook(LocalPlayChanged);
    if (!CtrWl_LoadConfig("sdmc:/3ds/twinembers/online.cfg") && CTR_WL_DEFAULT_RELAY[0])
    {
        char host[64];
        const char *colon = strrchr(CTR_WL_DEFAULT_RELAY, ':');
        size_t n = colon ? (size_t)(colon - CTR_WL_DEFAULT_RELAY) : strlen(CTR_WL_DEFAULT_RELAY);

        if (n < sizeof(host))
        {
            memcpy(host, CTR_WL_DEFAULT_RELAY, n);
            host[n] = 0;
            CtrWl_SetInternet(host, colon ? (uint16_t)strtoul(colon + 1, NULL, 10) : 0, CTR_WL_PUBLIC_ROOM);
        }
    }
    if (CtrWl_HasRelay())
    {
        void *socBuffer = memalign(0x1000, 0x20000);

        if (socBuffer != NULL && R_SUCCEEDED(socInit(socBuffer, 0x20000)))
        {
            atexit(ExitSockets);
            CtrLog_Write(CTR_LOG_GAME, "internet play: relay configured%s", CtrSettings_LocalPlay() ? " (local play chosen)" : "");
        }
        else
        {
            CtrWl_SetInternet(NULL, 0, NULL);
            CtrLog_Write(CTR_LOG_GAME, "internet play: sockets unavailable, local radio only");
        }
    }
    CtrPerf_SetMemory(gGbaShadow.vram, gGbaShadow.pltt, gGbaShadow.oam);
    CtrPerf_Init(SYSCLOCK_ARM11, (uintptr_t)AgbMain);
    KeepGameAtStart();
    if (setjmp(sAgbMainEntry) == 0)
        CtrLog_Write(CTR_LOG_GAME, "entering AgbMain");
    else
        CtrLog_Write(CTR_LOG_GAME, "soft reset %u: entering AgbMain again", sResets);
    AgbMain();
    CtrLog_Write(CTR_LOG_GAME, "AgbMain returned");
    CtrAudio_Shutdown();
    CtrFlash_Close();
    ShutdownPlatform();
    return 0;
}
