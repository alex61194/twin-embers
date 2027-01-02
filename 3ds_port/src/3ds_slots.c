/* Save slots and restoring a copy: file handling only (see include/3ds_slots.h). */
#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include "3ds_slots.h"

#define IMAGE_SIZE 131072u            /* the 128 KiB flash */
#define TRAILER_MAX 512u              /* what an emulator may append (see 3ds_flash.c) */
#define SECTOR_SIZE 4096u
#define SECTORS_PER_SLOT 14u
#define SECTOR_DATA 0xFF4u            /* the footer: id, checksum, signature, counter */
#define SECTOR_SIGNATURE 0x08012025u

static uint32_t Le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static unsigned Le16(const uint8_t *p) { return p[0] | p[1] << 8; }

bool CtrSlots_Path(const char *dir, int slot, char *out, size_t size)
{
    int n;

    if (!dir || !out || slot < 1 || slot > CTR_SLOT_COUNT)
        return false;
    if (slot == 1)
        n = snprintf(out, size, "%s/twinembers.sav", dir);
    else
        n = snprintf(out, size, "%s/twinembers-%d.sav", dir, slot);
    return n > 0 && (size_t)n < size;
}

static bool CfgPath(const char *dir, char *out, size_t size)
{
    int n = snprintf(out, size, "%s/slot.cfg", dir);
    return n > 0 && (size_t)n < size;
}

int CtrSlots_Active(const char *dir)
{
    char path[256], line[32];
    int slot = 1;
    FILE *f;

    if (!CfgPath(dir, path, sizeof(path)) || !(f = fopen(path, "r")))
        return 1;
    if (fgets(line, sizeof(line), f) && strncmp(line, "active=", 7) == 0)
    {
        slot = atoi(line + 7);
        if (slot < 1 || slot > CTR_SLOT_COUNT)
            slot = 1;
    }
    fclose(f);
    return slot;
}

bool CtrSlots_SetActive(const char *dir, int slot)
{
    char path[256], temp[264];
    FILE *f;
    bool ok;

    if (slot < 1 || slot > CTR_SLOT_COUNT || !CfgPath(dir, path, sizeof(path))
        || snprintf(temp, sizeof(temp), "%s.new", path) >= (int)sizeof(temp))
        return false;
    remove(temp);
    f = fopen(temp, "w");
    if (!f)
        return false;
    ok = fprintf(f, "active=%d\n", slot) > 0;
    if (fclose(f) != 0)
        ok = false;
    /* The settings file is not a save, so replacing it is fine; FAT cannot rename over a file, so it goes first. */
    if (ok)
    {
        remove(path);
        ok = rename(temp, path) == 0;
    }
    if (!ok)
        remove(temp);
    return ok;
}

static bool Exists(const char *path)
{
    return access(path, F_OK) == 0;
}

int CtrSlots_Existing(const char *dir)
{
    char path[256];
    int slot, n = 0;

    for (slot = 1; slot <= CTR_SLOT_COUNT; ++slot)
        if (CtrSlots_Path(dir, slot, path, sizeof(path)) && Exists(path))
            ++n;
    return n;
}

static char Gen3Char(uint8_t c)
{
    if (c >= 0xBB && c <= 0xD4)
        return (char)('A' + c - 0xBB);
    if (c >= 0xD5 && c <= 0xEE)
        return (char)('a' + c - 0xD5);
    if (c >= 0xA1 && c <= 0xAA)
        return (char)('0' + c - 0xA1);
    if (c == 0x00)
        return ' ';
    return '?';
}

/* Reads the file whole into `image` (IMAGE_SIZE bytes); true if it is a whole flash image, with or without the small trailer. */
static bool ReadImage(const char *path, uint8_t *image, long *fileSize)
{
    FILE *f = fopen(path, "rb");
    uint8_t rest[TRAILER_MAX + 1];
    size_t extra;
    bool ok;

    if (!f)
        return false;
    ok = fread(image, 1, IMAGE_SIZE, f) == IMAGE_SIZE;
    if (ok)
    {
        extra = fread(rest, 1, sizeof(rest), f);
        ok = !ferror(f) && extra <= TRAILER_MAX;
        if (fileSize)
            *fileSize = (long)(IMAGE_SIZE + extra);
    }
    fclose(f);
    return ok;
}

bool CtrSlots_Info(const char *path, CtrSlotInfo *out)
{
    static uint8_t image[IMAGE_SIZE];
    uint32_t bestCounter = 0;
    int bestBase = -1;
    unsigned half, s;

    memset(out, 0, sizeof(*out));
    out->exists = Exists(path);
    if (!out->exists)
        return false;
    out->valid = ReadImage(path, image, NULL);
    if (!out->valid)
        return true;
    /* Two save copies of 14 sectors; the game uses the one with the higher counter. Its sector 0 is SaveBlock2. */
    for (half = 0; half < 2; ++half)
    {
        const uint8_t *first = image + half * SECTORS_PER_SLOT * SECTOR_SIZE;

        for (s = 0; s < SECTORS_PER_SLOT; ++s)
        {
            const uint8_t *sec = first + s * SECTOR_SIZE;

            if (Le32(sec + SECTOR_DATA + 4) == SECTOR_SIGNATURE && Le16(sec + SECTOR_DATA) == 0)
            {
                uint32_t counter = Le32(sec + SECTOR_DATA + 8);

                if (counter != 0xFFFFFFFFu && (bestBase < 0 || counter > bestCounter))
                {
                    bestCounter = counter;
                    bestBase = (int)(half * SECTORS_PER_SLOT + s);
                }
            }
        }
    }
    if (bestBase >= 0)
    {
        const uint8_t *b2 = image + (size_t)bestBase * SECTOR_SIZE;
        unsigned i;

        for (i = 0; i < 8 && b2[i] != 0xFF; ++i)
            out->name[i] = Gen3Char(b2[i]);
        out->name[i] = 0;
        out->hours = Le16(b2 + 0x0E);
        out->minutes = b2[0x10];
        out->hasData = true;
    }
    return true;
}

static bool WriteWhole(const char *tempPath, const char *from)
{
    static uint8_t image[IMAGE_SIZE + TRAILER_MAX + 1];
    FILE *in = fopen(from, "rb");
    size_t n;
    int fd;
    FILE *out;
    bool ok;

    if (!in)
        return false;
    n = fread(image, 1, sizeof(image), in);
    ok = !ferror(in) && n >= IMAGE_SIZE && n <= IMAGE_SIZE + TRAILER_MAX;
    fclose(in);
    if (!ok)
        return false;
    remove(tempPath);
    fd = open(tempPath, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd < 0)
        return false;
    out = fdopen(fd, "wb");
    if (!out)
    {
        close(fd);
        remove(tempPath);
        return false;
    }
    ok = fwrite(image, 1, n, out) == n && fflush(out) == 0 && fsync(fileno(out)) == 0;
    if (fclose(out) != 0)
        ok = false;
    if (!ok)
        remove(tempPath);
    return ok;
}

bool CtrSlots_Copy(const char *from, const char *to)
{
    char temp[264];

    if (!from || !to || Exists(to) || snprintf(temp, sizeof(temp), "%s.new", to) >= (int)sizeof(temp))
        return false;
    if (!WriteWhole(temp, from))
        return false;
    if (rename(temp, to) != 0)
    {
        remove(temp);
        return false;
    }
    return true;
}

bool CtrSlots_Restore(const char *path, const char *copy)
{
    char temp[264], aside[280];
    int k;

    if (!path || !copy || snprintf(temp, sizeof(temp), "%s.new", path) >= (int)sizeof(temp))
        return false;
    if (!WriteWhole(temp, copy))
        return false;
    if (Exists(path))
    {
        for (k = 1; k <= 9; ++k)
        {
            if (snprintf(aside, sizeof(aside), "%s.before-restore-%d", path, k) >= (int)sizeof(aside))
                break;
            if (!Exists(aside))
                break;
        }
        if (k > 9 || rename(path, aside) != 0)
        {
            remove(temp);
            return false;
        }
        if (rename(temp, path) != 0)
        {
            rename(aside, path);          /* put the save back */
            remove(temp);
            return false;
        }
        return true;
    }
    if (rename(temp, path) != 0)
    {
        remove(temp);
        return false;
    }
    return true;
}
