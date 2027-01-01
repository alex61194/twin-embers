/* FireRed-compatible 128 KiB flash image stored on SD. No GBA bus accesses. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include "global.h"
#include "gba/flash_internal.h"
#include "3ds_flash.h"
#ifdef __arm__
#include <sys/stat.h>
#include "3ds_log.h"
#define HW_SAVE_TRACE(...) CtrLog_Write(CTR_LOG_FS, __VA_ARGS__)
#else
#define HW_SAVE_TRACE(...) ((void)0)
#endif

#define FLASH_SECTOR_SIZE 4096u
#define FLASH_SECTOR_COUNT 32u

/* What a save file may carry after the flash: mGBA and cartridge dumpers
 * append a few bytes (mGBA's clock footer is 16). Kept in the file as it is:
 * saves write only inside the flash. */
#define SAVE_TRAILER_MAX 512u

static u8 sImage[FLASH_ROM_SIZE_1M];
static u8 sTrailer[SAVE_TRAILER_MAX + 1];
static FILE *sFile;
static u32 sDirtySectors;

static const struct FlashType sFlashType = {
    FLASH_ROM_SIZE_1M,
    { FLASH_SECTOR_SIZE, 12, FLASH_SECTOR_COUNT, 0 },
    { 0, 0 },
    { { 0xc2, 0x09 } },
};

u16 gFlashNumRemainingBytes;
u8 gFlashTimeoutFlag;
u8 (*PollFlashStatus)(u8 *);
u16 (*WaitForFlashWrite)(u8, u8 *, u8);
const u16 *gFlashMaxTime;
const struct FlashType *gFlash = &sFlashType;

static u16 WriteByte(u16 sector, u32 offset, u8 value)
{
    if (sector >= FLASH_SECTOR_COUNT || offset >= FLASH_SECTOR_SIZE)
        return 0x80ff;
    sImage[sector * FLASH_SECTOR_SIZE + offset] = value;
    sDirtySectors |= 1u << sector;
    return 0;
}

static u16 EraseSector(u16 sector)
{
    if (sector >= FLASH_SECTOR_COUNT)
        return 0x80ff;
    memset(sImage + sector * FLASH_SECTOR_SIZE, 0xff, FLASH_SECTOR_SIZE);
    sDirtySectors |= 1u << sector;
    return 0;
}

static u16 EraseChip(void)
{
    memset(sImage, 0xff, sizeof(sImage));
    sDirtySectors = UINT32_MAX;
    return 0;
}

static u16 WriteSector(u16 sector, void *src)
{
    if (sector >= FLASH_SECTOR_COUNT || !src)
        return 0x80ff;
    memcpy(sImage + sector * FLASH_SECTOR_SIZE, src, FLASH_SECTOR_SIZE);
    sDirtySectors |= 1u << sector;
    return 0;
}

u16 (*ProgramFlashByte)(u16, u32, u8) = WriteByte;
u16 (*ProgramFlashSector)(u16, void *) = WriteSector;
u16 (*EraseFlashChip)(void) = EraseChip;
u16 (*EraseFlashSector)(u16) = EraseSector;

/* O_EXCL is essential: neither migration nor a fresh save may truncate a
 * destination that exists (including one created between the existence check
 * and this open). Only files created by this invocation may be removed. */
static FILE *CreateExclusive(const char *path)
{
    int fd = open(path, O_RDWR | O_CREAT | O_EXCL, 0666);
    if (fd < 0)
        return NULL;
    FILE *file = fdopen(fd, "wb+");
    if (!file)
    {
        int error = errno;
        close(fd);
        remove(path);
        errno = error;
    }
    return file;
}

/* The flash image, then at most SAVE_TRAILER_MAX bytes after it. A truncated
 * file, a longer one (another game's 256 KiB or 1 MiB image) or a read error
 * is refused. */
static bool ReadSave(FILE *file, u8 *image, size_t *trailerLength)
{
    if (fread(image, 1, sizeof(sImage), file) != sizeof(sImage))
        return false;
    size_t length = fread(sTrailer, 1, sizeof(sTrailer), file);
    if (ferror(file) || length > SAVE_TRAILER_MAX)
        return false;
    *trailerLength = length;
    return true;
}

/* A new save file is written beside its final name and only then renamed to it, so a power cut or a failed write in the middle leaves no
 * file of the wrong size under the real name (which the next start would refuse for good) and the migration can run again. */
static bool NewPath(const char *path, char *out, size_t size)
{
    return snprintf(out, size, "%s.new", path) < (int)size;
}

bool CtrFlash_Init(const char *path)
{
    memset(sImage, 0xff, sizeof(sImage));
    sDirtySectors = 0;
    sFile = fopen(path, "rb+");
    if (sFile)
    {
        /* A truncated, oversized or unreadable save is an error, never a
         * partially blank image that the game could treat as a new game. */
        size_t trailer;
        bool ok = ReadSave(sFile, sImage, &trailer);
        if (!ok || fseek(sFile, 0, SEEK_SET) != 0)
        {
            fclose(sFile);
            sFile = NULL;
            HW_SAVE_TRACE("HW SAVE ERROR invalid or unreadable save %s", path);
            return false;
        }
        return true;
    }
    if (errno != ENOENT)
        return false;
    char fresh[256];
    if (!NewPath(path, fresh, sizeof(fresh)))
        return false;
    remove(fresh);                                    /* one a cut left behind */
    sFile = CreateExclusive(fresh);
    if (!sFile)
        return false;
    sDirtySectors = UINT32_MAX;
    if (!CtrFlash_Flush())
    {
        fclose(sFile);
        sFile = NULL;
        remove(fresh);
        return false;
    }
    if (fclose(sFile) != 0)
    {
        sFile = NULL;
        remove(fresh);
        return false;
    }
    sFile = NULL;
    if (rename(fresh, path) != 0)
    {
        remove(fresh);
        return false;
    }
    sFile = fopen(path, "rb+");
    return sFile != NULL;
}

bool CtrFlash_InitMigrating(const char *path, const char *legacyPath,
                            const char *fallbackPath)
{
    FILE *current = fopen(path, "rb");
    if (current)
    {
        if (fclose(current) != 0)
            return false;
        return CtrFlash_Init(path);
    }
    if (errno != ENOENT)
        return false;

    const char *sources[] = { legacyPath, fallbackPath };
    for (unsigned i = 0; i < sizeof(sources) / sizeof(sources[0]); ++i)
    {
        if (!sources[i])
            continue;
        FILE *old = fopen(sources[i], "rb");
        if (!old)
        {
            if (errno != ENOENT)
                return false;
            continue;
        }
        /* Validate the complete source before creating the destination. */
        unsigned char *image = sImage;
        size_t trailer = 0;
        bool ok = ReadSave(old, image, &trailer);
        if (fclose(old) != 0)
            ok = false;
        if (!ok)
        {
            HW_SAVE_TRACE("HW SAVE ERROR invalid or unreadable legacy save %s", sources[i]);
            return false;
        }
        char fresh[256];
        if (!NewPath(path, fresh, sizeof(fresh)))
            return false;
        remove(fresh);                                /* one a cut left behind */
        FILE *copy = CreateExclusive(fresh);
        if (!copy)
        {
            HW_SAVE_TRACE("HW SAVE ERROR cannot create migration destination %s errno=%d", path, errno);
            return false;
        }
        ok = fwrite(image, 1, sizeof(sImage), copy) == sizeof(sImage)
             && fwrite(sTrailer, 1, trailer, copy) == trailer;
        if (fflush(copy) != 0)
            ok = false;
        if (fclose(copy) != 0)
            ok = false;
        if (ok && rename(fresh, path) != 0)
            ok = false;
        if (!ok)
        {
            /* No fallthrough to fresh-save creation after any copy failure. */
            remove(fresh);
            HW_SAVE_TRACE("HW SAVE ERROR copying %s -> %s", sources[i], path);
            return false;
        }
        HW_SAVE_TRACE("HW SAVE migrated %s -> %s", sources[i], path);
        return CtrFlash_Init(path);
    }
    return CtrFlash_Init(path);
}

/* A sector is clean only once fflush and fsync have confirmed every byte written: fwrite
 * only fills the stdio buffer. A failed seek, write or flush leaves all of this
 * pass's sectors pending and clears the stream error, so a retry rewrites them
 * (each at its own fixed offset) and never reports a save it did not write. */
bool CtrFlash_Flush(void)
{
    if (!sFile)
        return false;
    u32 pending = sDirtySectors;
    if (pending == 0)
        return true;
    for (u32 sector = 0; sector < FLASH_SECTOR_COUNT; ++sector)
    {
        if (!(pending & (1u << sector)))
            continue;
        if (fseek(sFile, sector * FLASH_SECTOR_SIZE, SEEK_SET) != 0
            || fwrite(sImage + sector * FLASH_SECTOR_SIZE, 1,
                      FLASH_SECTOR_SIZE, sFile) != FLASH_SECTOR_SIZE)
        {
            clearerr(sFile);
            HW_SAVE_TRACE("HW SAVE ERROR writing sector %u", (unsigned)sector);
            return false;
        }
    }
    if (fflush(sFile) != 0)
    {
        clearerr(sFile);
        HW_SAVE_TRACE("HW SAVE ERROR flushing the save");
        return false;
    }
    /* fflush only hands the bytes to the file system: fsync commits them to the SD card (FSFILE_Flush), so a power cut or a crash
     * right after a save does not lose it. The sectors stay pending when it fails, like any failed write. */
    if (fsync(fileno(sFile)) != 0)
    {
        clearerr(sFile);
        HW_SAVE_TRACE("HW SAVE ERROR committing the save");
        return false;
    }
    sDirtySectors &= ~pending;
    return true;
}

bool CtrFlash_Close(void)
{
    if (!sFile)
        return true;
    /* One retry: the failed attempt cleared the stream error. */
    bool ok = CtrFlash_Flush() || CtrFlash_Flush();
    if (fclose(sFile) != 0)
        ok = false;
    sFile = NULL;
    if (!ok)
        HW_SAVE_TRACE("HW SAVE ERROR closing the save");
    return ok;
}

/* A copy of the save as it was read at start (CtrFlash_Init), next to it. It is written
 * to a temporary file first and only then takes the place of the previous copy, so a
 * failed write never costs the copy already there. A blank card has nothing to keep and
 * keeps the old copy. Best effort: the game runs without it. */
bool CtrFlash_Backup(const char *backupPath)
{
    char temp[256];
    size_t i;

    if (!sFile || !backupPath || sDirtySectors != 0)
        return false;
    for (i = 0; i < sizeof(sImage) && sImage[i] == 0xff; ++i)
        ;
    if (i == sizeof(sImage))
        return false;

    /* A start whose save is the same as the copy already there leaves .bak and .prev as
     * they are. Otherwise two starts with no save in between would rotate the same image
     * twice and push the last good copy out of .prev. Compared in chunks so no second
     * 128 KiB buffer is needed. */
    FILE *cur = fopen(backupPath, "rb");
    if (cur)
    {
        static u8 sCmp[4096];
        size_t off = 0, n;
        bool same = true;

        while (same && (n = fread(sCmp, 1, sizeof(sCmp), cur)) > 0)
        {
            if (off + n > sizeof(sImage) || memcmp(sCmp, sImage + off, n) != 0)
                same = false;
            off += n;
        }
        fclose(cur);
        if (same && off == sizeof(sImage))
            return true;
    }
    if (snprintf(temp, sizeof(temp), "%s.tmp", backupPath) >= (int)sizeof(temp))
        return false;
    remove(temp);
    FILE *out = fopen(temp, "wb");
    if (!out)
    {
        HW_SAVE_TRACE("HW SAVE backup: cannot create %s errno=%d", temp, errno);
        return false;
    }
    bool ok = fwrite(sImage, 1, sizeof(sImage), out) == sizeof(sImage);
    if (fflush(out) != 0)
        ok = false;
    if (fclose(out) != 0)
        ok = false;
    if (ok)
    {
        /* The copy of the start before this one is kept as .prev, so a session that ended with a bad save does not cost the last good copy
         * at the next start (which would otherwise replace the only one). */
        char previous[256];

        if (snprintf(previous, sizeof(previous), "%s.prev", backupPath) < (int)sizeof(previous))
        {
            remove(previous);
            rename(backupPath, previous);
        }
        ok = rename(temp, backupPath) == 0;
    }
    if (!ok)
    {
        remove(temp);
        HW_SAVE_TRACE("HW SAVE backup failed: %s", backupPath);
        return false;
    }
    HW_SAVE_TRACE("HW SAVE backup written: %s", backupPath);
    return true;
}

/* The save at path is there but refused (truncated, oversized, unreadable): put the last good
 * copy in its place, trying backupPath and then backupPath.prev. The refused file is kept as
 * path.bad, never deleted, and a copy that is not a whole flash image is never used. Call only
 * after CtrFlash_Init(path) failed; returns what CtrFlash_Init(path) returns afterwards. */
bool CtrFlash_InitFromBackup(const char *path, const char *backupPath)
{
    char previous[256], bad[256], fresh[256];
    const char *sources[2];
    unsigned i;

    if (!path || !backupPath || !NewPath(path, fresh, sizeof(fresh))
        || snprintf(bad, sizeof(bad), "%s.bad", path) >= (int)sizeof(bad)
        || snprintf(previous, sizeof(previous), "%s.prev", backupPath) >= (int)sizeof(previous))
        return false;
    FILE *present = fopen(path, "rb");
    if (!present)
        return false;                       /* a missing save is a new game, not a recovery */
    fclose(present);
    sources[0] = backupPath;
    sources[1] = previous;
    for (i = 0; i < 2; ++i)
    {
        size_t trailer;
        FILE *in = fopen(sources[i], "rb");
        bool good;

        if (!in)
            continue;
        good = ReadSave(in, sImage, &trailer);
        fclose(in);
        if (!good)
            continue;
        remove(fresh);
        FILE *out = CreateExclusive(fresh);
        if (!out)
            return false;
        good = fwrite(sImage, 1, sizeof(sImage), out) == sizeof(sImage)
            && (trailer == 0 || fwrite(sTrailer, 1, trailer, out) == trailer);
        if (fflush(out) != 0)
            good = false;
        if (fclose(out) != 0)
            good = false;
        remove(bad);
        if (!good || rename(path, bad) != 0)
        {
            remove(fresh);
            return false;
        }
        if (rename(fresh, path) != 0)
        {
            rename(bad, path);              /* put the refused file back */
            return false;
        }
        HW_SAVE_TRACE("HW SAVE restored %s from %s (refused file kept as %s)", path, sources[i], bad);
        return CtrFlash_Init(path);
    }
    return false;
}

u16 IdentifyFlash(void)
{
    gFlash = &sFlashType;
    return 0;
}

u16 SetFlashTimerIntr(u8 timerNum, void (**intrFunc)(void))
{
    (void)timerNum;
    (void)intrFunc;
    return 0;
}

void ReadFlash(u16 sector, u32 offset, void *dest, u32 size)
{
    if (!dest || sector >= FLASH_SECTOR_COUNT || offset > FLASH_SECTOR_SIZE
        || size > FLASH_SECTOR_SIZE - offset)
        return;
    memcpy(dest, sImage + sector * FLASH_SECTOR_SIZE + offset, size);
}

u32 ProgramFlashSectorAndVerify(u16 sector, u8 *src)
{
    if (WriteSector(sector, src))
        return 0x80ff;
    return memcmp(sImage + sector * FLASH_SECTOR_SIZE, src,
                  FLASH_SECTOR_SIZE) == 0 ? 0 : 0x80ff;
}

u32 ProgramFlashSectorAndVerifyNBytes(u16 sector, void *src, u32 size)
{
    if (size > FLASH_SECTOR_SIZE || WriteSector(sector, src))
        return 0x80ff;
    return memcmp(sImage + sector * FLASH_SECTOR_SIZE, src, size) == 0
        ? 0 : 0x80ff;
}
