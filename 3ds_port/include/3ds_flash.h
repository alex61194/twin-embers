#ifndef CTR_FLASH_H
#define CTR_FLASH_H

#include <stdbool.h>

bool CtrFlash_Init(const char *path);
/* Keep an existing destination; otherwise copy the first present legacy save.
 * Sources are untouched. Any read/write/close error aborts initialization.
 * Only if both sources are absent may a new blank save be created. */
bool CtrFlash_InitMigrating(const char *path, const char *legacyPath,
                            const char *fallbackPath);
/* Writes the pending sectors; true only once the write is confirmed. On failure they stay pending. */
bool CtrFlash_Flush(void);
/* Right after CtrFlash_Init: a copy of the save as read, at backupPath (best effort). */
bool CtrFlash_Backup(const char *backupPath);
/* After CtrFlash_Init(path) refused an existing save: restores backupPath (or backupPath.prev) over it,
 * keeping the refused file as path.bad, and opens it. False if there is no whole copy. */
bool CtrFlash_InitFromBackup(const char *path, const char *backupPath);
/* Flushes (one retry) and closes; false if anything pending could not be written. */
bool CtrFlash_Close(void);

#endif
