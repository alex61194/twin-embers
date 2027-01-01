#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "global.h"
#include "gba/flash_internal.h"
#include "3ds_flash.h"

int main(void)
{
    const char *path = "build/flash-test.sav";
    u8 sector[4096];
    u8 readback[4096];
    memset(sector, 0x42, sizeof(sector));
    remove(path);
    assert(CtrFlash_Init(path));
    assert(IdentifyFlash() == 0);
    ReadFlash(0, 0, readback, sizeof(readback));
    assert(readback[0] == 0xff && readback[4095] == 0xff);
    assert(ProgramFlashSectorAndVerify(31, sector) == 0);
    assert(ProgramFlashByte(31, 15, 0x17) == 0);
    assert(CtrFlash_Flush());
    CtrFlash_Close();
    assert(CtrFlash_Init(path));
    ReadFlash(31, 0, readback, sizeof(readback));
    assert(readback[0] == 0x42 && readback[15] == 0x17);
    assert(EraseFlashSector(31) == 0);
    assert(CtrFlash_Flush());
    CtrFlash_Close();
    FILE *file = fopen(path, "rb");
    assert(file);
    assert(fseek(file, 0, SEEK_END) == 0);
    assert(ftell(file) == 131072);
    fclose(file);
    remove(path);

    /* Save renamed to twinembers.sav: an old firered.sav is copied once and left in place. */
    const char *legacy = "build/flash-test-legacy.sav";
    const char *renamed = "build/flash-test-twinembers.sav";
    remove(legacy);
    remove(renamed);
    assert(CtrFlash_Init(legacy));
    assert(ProgramFlashSectorAndVerify(3, sector) == 0);
    assert(CtrFlash_Flush());
    CtrFlash_Close();
    assert(CtrFlash_InitMigrating(renamed, legacy, NULL));
    ReadFlash(3, 0, readback, sizeof(readback));
    assert(readback[0] == 0x42 && readback[4095] == 0x42);
    assert(ProgramFlashByte(3, 0, 0x01) == 0);   /* progress after migration lands in the new file only */
    assert(CtrFlash_Flush());
    CtrFlash_Close();
    assert(CtrFlash_InitMigrating(renamed, legacy, NULL));   /* new file exists: the old one is not copied again */
    ReadFlash(3, 0, readback, sizeof(readback));
    assert(readback[0] != 0x42);                          /* the new file kept its own progress */
    CtrFlash_Close();
    assert(CtrFlash_Init(legacy));
    ReadFlash(3, 0, readback, sizeof(readback));
    assert(readback[0] == 0x42);                       /* legacy file untouched */
    CtrFlash_Close();
    remove(legacy);
    remove(renamed);
    /* Neither exists: a fresh save is created under the new name. */
    assert(CtrFlash_InitMigrating(renamed, legacy, NULL));
    CtrFlash_Close();
    file = fopen(renamed, "rb");
    assert(file);
    fclose(file);
    file = fopen(legacy, "rb");
    assert(!file);
    remove(renamed);
    /* Fallback is used only when the preferred source is absent. */
    assert(CtrFlash_Init(legacy));
    assert(ProgramFlashSectorAndVerify(3, sector) == 0);
    CtrFlash_Close();
    assert(CtrFlash_InitMigrating(renamed, "build/absent.sav", legacy));
    ReadFlash(3, 0, readback, sizeof(readback));
    assert(readback[0] == 0x42);
    CtrFlash_Close();
    remove(renamed);

    /* Destination creation failure must not silently start a new game. */
    assert(!CtrFlash_InitMigrating("build/absent-dir/save.sav", legacy, NULL));
    /* Invalid preferred source must not fall through to a valid fallback. */
    file = fopen(renamed, "wb");
    assert(file);
    assert(fputs("truncated", file) >= 0);
    assert(fclose(file) == 0);
    assert(!CtrFlash_InitMigrating(path, renamed, legacy));
    assert(fopen(path, "rb") == NULL);
    /* Invalid existing destination must stay untouched. */
    assert(!CtrFlash_InitMigrating(renamed, legacy, NULL));
    file = fopen(renamed, "rb");
    assert(file && fseek(file, 0, SEEK_END) == 0 && ftell(file) == 9);
    fclose(file);
    remove(legacy);
    remove(renamed);

    /* Backup at start: a copy of the save as read, in place of the previous copy;
     * a blank card keeps the copy there. */
    const char *backup = "build/flash-test.sav.bak";
    remove(backup);
    remove(path);
    assert(CtrFlash_Init(path));
    assert(!CtrFlash_Backup(backup));                 /* blank: nothing to keep */
    assert(fopen(backup, "rb") == NULL);
    assert(ProgramFlashSectorAndVerify(5, sector) == 0);
    assert(CtrFlash_Flush());
    CtrFlash_Close();
    assert(CtrFlash_Init(path));
    assert(CtrFlash_Backup(backup));
    assert(ProgramFlashByte(5, 0, 0x01) == 0);       /* play after the copy does not reach it */
    assert(CtrFlash_Flush());
    CtrFlash_Close();
    file = fopen(backup, "rb");
    assert(file && fseek(file, 0, SEEK_END) == 0 && ftell(file) == 131072);
    assert(fseek(file, 5 * 4096, SEEK_SET) == 0 && fgetc(file) == 0x42);
    fclose(file);
    assert(CtrFlash_Init(path));
    assert(CtrFlash_Backup(backup));                  /* the next start replaces it */
    CtrFlash_Close();
    file = fopen(backup, "rb");
    assert(file && fseek(file, 5 * 4096, SEEK_SET) == 0 && fgetc(file) == 0x01);
    fclose(file);
    assert(fopen("build/flash-test.sav.bak.tmp", "rb") == NULL);
    /* the copy before it is kept as .prev: after a session that ended with a bad save, the next start does not cost the last good copy */
    file = fopen("build/flash-test.sav.bak.prev", "rb");
    assert(file && fseek(file, 5 * 4096, SEEK_SET) == 0 && fgetc(file) == 0x42);
    fclose(file);
    remove(path);
    assert(CtrFlash_Init(path));                      /* a deleted save starts blank... */
    assert(!CtrFlash_Backup(backup));
    CtrFlash_Close();
    file = fopen(backup, "rb");                       /* ...and the last copy survives */
    assert(file && fseek(file, 5 * 4096, SEEK_SET) == 0 && fgetc(file) == 0x01);
    fclose(file);
    remove(path);
    remove(backup);
    remove("build/flash-test.sav.bak.prev");

    /* A refused save (cut short) is replaced by the last good copy; the refused file is kept as .bad. */
    remove(path);
    assert(CtrFlash_Init(path));
    assert(ProgramFlashSectorAndVerify(5, sector) == 0);
    assert(CtrFlash_Flush());
    CtrFlash_Close();
    assert(CtrFlash_Init(path));
    assert(CtrFlash_Backup(backup));
    CtrFlash_Close();
    file = fopen(path, "wb");
    assert(file && fputs("truncated", file) >= 0 && fclose(file) == 0);
    assert(!CtrFlash_Init(path));
    assert(CtrFlash_InitFromBackup(path, backup));
    ReadFlash(5, 0, readback, sizeof(readback));
    assert(readback[0] == 0x42);
    CtrFlash_Close();
    file = fopen("build/flash-test.sav.bad", "rb");
    assert(file && fseek(file, 0, SEEK_END) == 0 && ftell(file) == 9);
    fclose(file);
    /* A copy that is not a whole image is never used; a missing save is not a recovery. */
    file = fopen(path, "wb");
    assert(file && fputs("truncated", file) >= 0 && fclose(file) == 0);
    file = fopen(backup, "wb");
    assert(file && fputs("also short", file) >= 0 && fclose(file) == 0);
    assert(!CtrFlash_InitFromBackup(path, backup));
    file = fopen(path, "rb");
    assert(file && fseek(file, 0, SEEK_END) == 0 && ftell(file) == 9);
    fclose(file);
    remove(path);
    assert(!CtrFlash_InitFromBackup(path, backup));
    remove(backup);
    remove("build/flash-test.sav.bak.prev");
    remove("build/flash-test.sav.bad");

    /* A new save is written beside its name and renamed into place: a cut in the middle leaves a .new file, never a short save under the
     * real name, and the next start goes on from there (creating a blank card, or migrating the old save again). */
    const char *cut = "build/flash-test-cut.sav";
    const char *cutNew = "build/flash-test-cut.sav.new";
    remove(cut);
    file = fopen(cutNew, "wb");
    assert(file && fwrite("half a save", 1, 11, file) == 11);
    fclose(file);
    assert(CtrFlash_Init(cut));                       /* a blank card with a .new left by a cut */
    CtrFlash_Close();
    assert(fopen(cutNew, "rb") == NULL);
    file = fopen(cut, "rb");
    assert(file && fseek(file, 0, SEEK_END) == 0 && ftell(file) == 131072);
    fclose(file);
    remove(cut);
    assert(CtrFlash_Init(legacy));
    assert(ProgramFlashSectorAndVerify(9, sector) == 0);
    assert(CtrFlash_Flush());
    CtrFlash_Close();
    file = fopen(cutNew, "wb");
    assert(file && fwrite("half a save", 1, 11, file) == 11);
    fclose(file);
    assert(CtrFlash_InitMigrating(cut, legacy, NULL)); /* the migration with a .new left by a cut */
    ReadFlash(9, 0, readback, sizeof(readback));
    assert(readback[0] == 0x42);
    CtrFlash_Close();
    assert(fopen(cutNew, "rb") == NULL);
    remove(cut);
    remove(legacy);
    return 0;
}
