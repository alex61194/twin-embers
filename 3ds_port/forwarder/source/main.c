// HOME Menu forwarder for Twin Embers.
//
// Adapted from the forwarder of ZallaxDev's pokeemerald-3Ds-dualscreen
// (3ds_port/forwarder, MIT; see licenses/ZallaxDev-MIT.txt and NOTICE.md).
//
// Installed once as a CIA, it starts sdmc:/3ds/twinembers/twinembers.3dsx or the Spanish, German or French
// game (twinembers-es/-de/-fr.3dsx, as the release names them), the newest of those there when several are, so
// updating the game only ever replaces the 3DSX. It asks Luma3DS's hb:ldr to
// load that file, makes its own title the one Luma loads 3DSX files through
// (no Homebrew Launcher title has to be installed) and restarts itself, so Luma
// starts the game in its place. It passes Luma's previous 3DSX title to the game
// (3ds_forwarder.h), which puts it back as soon as it starts: the next start of
// this title runs this code again, and the usual Homebrew Launcher entry keeps
// working. When Luma3DS, the game or its pack is missing it stays on the top
// screen with a checklist and what to do, instead of starting a game that
// cannot run.

#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "3ds_forwarder.h"

// The games it starts: the English game's name, the Spanish game's, the German game's and the French game's.
static const char *const kTargets[] = {"/3ds/twinembers/twinembers.3dsx", "/3ds/twinembers/twinembers-es.3dsx", "/3ds/twinembers/twinembers-de.3dsx", "/3ds/twinembers/twinembers-fr.3dsx"};
#define PACK_PATH      "sdmc:/3ds/twinembers/twinembers.pak"
#ifndef TWIN_EMBERS_VERSION
#define TWIN_EMBERS_VERSION "?"
#endif
#define FORWARDER_TID  0x0004000001086500ULL   // forwarder-rsf.yml UniqueId 0x10865

// Luma3DS shared config page (private layout, stable since v10).
typedef struct {
    u64 hbldr3dsxTid;
    u64 selectedHbldr3dsxTid;
    bool useHbldr;
} LumaSharedConfig;
#define LUMA_SHARED_CONFIG ((volatile LumaSharedConfig *)(OS_SHAREDCFG_VADDR + 0x800))
_Static_assert(0x800 + __builtin_offsetof(LumaSharedConfig, selectedHbldr3dsxTid)
               == CTR_FORWARDER_LUMA_SELECTED_TID_OFFSET, "the game restores the same field");

// hb:ldr reads whole fixed-size buffers, whatever size is declared.
static char sTarget[0x400] __attribute__((aligned(4)));
static u32 sArgv[0x400 / 4];

static Result HbldrSetTarget(Handle h, const char *path)
{
    u32 *cmd = getThreadCommandBuffer();
    memset(sTarget, 0, sizeof(sTarget));
    strncpy(sTarget, path, sizeof(sTarget) - 1);
    cmd[0] = IPC_MakeHeader(2, 0, 2);
    cmd[1] = IPC_Desc_StaticBuffer(sizeof(sTarget), 0);
    cmd[2] = (u32)sTarget;
    Result res = svcSendSyncRequest(h);
    return R_FAILED(res) ? res : (Result)cmd[1];
}

// argv[0] is the game's path (its RomFS), argv[1] the title to restore.
static Result HbldrSetArgv(Handle h, const char *argv0, u64 restoreTid)
{
    u32 *cmd = getThreadCommandBuffer();
    char *p = (char *)&sArgv[1];
    sArgv[0] = 2;
    p += sprintf(p, "%s", argv0) + 1;
    sprintf(p, CTR_FORWARDER_RESTORE_ARG "%016llX", (unsigned long long)restoreTid);
    cmd[0] = IPC_MakeHeader(3, 0, 2);
    cmd[1] = IPC_Desc_StaticBuffer(sizeof(sArgv), 1);
    cmd[2] = (u32)sArgv;
    Result res = svcSendSyncRequest(h);
    return R_FAILED(res) ? res : (Result)cmd[1];
}

static bool IsLuma(void)
{
    s64 version;
    return R_SUCCEEDED(svcGetSystemInfo(&version, 0x10000, 0));
}

// What the shortcut needs before it can hand over: Luma3DS's hb:ldr, the game and its pack.
typedef struct {
    bool luma, game, pack;
    const char *target;     // the game found (its SD path), or the usual name when none is
} Checks;

static bool FileExists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0;
}

// Whether a file is there and, if the card keeps it, its modification time (0 when it does not).
static bool FileTime(const char *path, time_t *when)
{
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0)
        return false;
    *when = st.st_mtime;
    return true;
}

static Checks Check(void)
{
    Checks c;
    c.luma = IsLuma() && LUMA_SHARED_CONFIG->useHbldr;
    // Both on the card (the language changed): the one copied or installed last, the first name when the card keeps
    // no times.
    time_t newest = 0;
    c.game = false;
    c.target = kTargets[0];
    for (unsigned i = 0; i < sizeof(kTargets) / sizeof(kTargets[0]); ++i)
    {
        char path[64];
        snprintf(path, sizeof(path), "sdmc:%s", kTargets[i]);
        time_t when = 0;
        if (FileTime(path, &when) && (!c.game || when > newest))
        {
            c.game = true;
            c.target = kTargets[i];
            newest = when;
        }
    }
    c.pack = FileExists(PACK_PATH);
    return c;
}

// Prepares hb:ldr and Luma's 3DSX title; on success main() returns and
// libctru's chainloader restarts this title, which Luma loads as the game.
static Result Forward(const char *target, u64 *chainTid)
{
    char argv0[64];
    snprintf(argv0, sizeof(argv0), "sdmc:%s", target);
    u64 selfTid;
    if (R_FAILED(APT_GetProgramID(&selfTid)))
        selfTid = FORWARDER_TID;
    u64 previousTid = LUMA_SHARED_CONFIG->selectedHbldr3dsxTid;
    // A previous run whose game did not restore it (an older 3DSX): never hand
    // the game our own title, or the Homebrew Launcher entry stays ours.
    if (previousTid == selfTid || !CtrForwarder_IsApplicationTid(previousTid))
        previousTid = LUMA_SHARED_CONFIG->hbldr3dsxTid;

    Handle hbldr;
    // A global named port, not an srv service (srv would wait for it forever).
    Result res = svcConnectToPort(&hbldr, "hb:ldr");
    if (R_SUCCEEDED(res))
    {
        res = HbldrSetTarget(hbldr, target);
        if (R_SUCCEEDED(res))
            res = HbldrSetArgv(hbldr, argv0, previousTid);
        svcCloseHandle(hbldr);
    }
    if (R_FAILED(res))
        return res;

    // Luma's PM makes the selected title current when this process exits;
    // the restart is then loaded as the 3DSX.
    LUMA_SHARED_CONFIG->selectedHbldr3dsxTid = selfTid;
    *chainTid = selfTid;
    return 0;
}

// The console's colours (libctru's ANSI subset).
#define C_TITLE "\x1b[33;1m"
#define C_OK    "\x1b[32;1m"
#define C_MISS  "\x1b[31;1m"
#define C_DIM   "\x1b[37m"
#define C_TEXT  "\x1b[37;1m"
#define C_RESET "\x1b[0m"

static void Line(bool ok, const char *what)
{
    printf(" %s%s%s %s\n", ok ? C_OK : C_MISS, ok ? "[ OK ]" : "[MISS]", C_TEXT, what);
}

// The checklist on the top screen and, below it, what to do about the first thing missing.
static void Explain(Checks c, Result res)
{
    printf("\n " C_TITLE "TWIN EMBERS  v" TWIN_EMBERS_VERSION "\n " C_DIM "HOME Menu shortcut\n\n");
    Line(c.luma, "Luma3DS");
    char game[64];
    snprintf(game, sizeof(game), "Game:  %s", c.target);
    Line(c.game, game);
    Line(c.pack, "Pack:  /3ds/twinembers/twinembers.pak");
    printf("\n" C_TEXT);
    if (!c.luma)
        printf(" This shortcut needs Luma3DS.\n\n"
               " Update Luma3DS, or start the game from\n"
               " the Homebrew Launcher.\n");
    else if (!c.game)
        printf(" The game is not on the SD card.\n\n"
               " Copy twinembers.3dsx (or the Spanish, German\n"
               " or French one: -es, -de, -fr) from the\n"
               " latest release\n"
               " to the folder above:\n\n"
               "   " C_TITLE "github.com/alex61194/twin-embers" C_TEXT "\n");
    else if (!c.pack)
        printf(" The pack is missing.\n\n"
               " Make twinembers.pak from your own FireRed ROM\n"
               " with the Twin Embers Builder (PC or web page):\n\n"
               "   " C_TITLE "alex61194.github.io/twin-embers" C_TEXT "\n\n"
               " and copy it next to twinembers.3dsx.\n");
    else
        printf(" Luma3DS refused to load the game (hb:ldr).\n\n"
               " Update Luma3DS, or start the game from\n"
               " the Homebrew Launcher.\n\n"
               " " C_DIM "Error 0x%08lX\n", (unsigned long)res);
    printf("\x1b[27;1H " C_DIM "Press START to go back to the HOME Menu." C_RESET);
}

int main(void)
{
    Checks c = Check();
    Result res = -1;
    u64 chainTid = 0;

    if (c.luma && c.game && c.pack)
    {
        res = Forward(c.target, &chainTid);
        if (R_SUCCEEDED(res))
        {
            aptSetChainloader(chainTid, MEDIATYPE_SD);
            return 0;
        }
    }

    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    Explain(c, res);
    while (aptMainLoop())
    {
        hidScanInput();
        if (hidKeysDown() & KEY_START)
            break;
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }
    gfxExit();
    return 0;
}
