#ifndef CTR_SLOTS_H
#define CTR_SLOTS_H

#include <stdbool.h>
#include <stddef.h>

/* Save slots. Slot 1 is the save the port always had (twinembers.sav, nothing is moved or renamed); slots 2..5 are
 * twinembers-2.sav .. twinembers-5.sav beside it, each with its own .bak / .bak.prev copies. Nothing here ever
 * deletes or overwrites a save: a copy goes only to a name that is free, and a restore keeps the save it replaces
 * as <save>.before-restore-N. The functions take plain paths and touch no engine code, so they run on a PC. */
#define CTR_SLOT_COUNT 5

typedef struct {
    bool exists;              /* the file is there */
    bool valid;               /* it is a whole flash image */
    bool hasData;             /* a game is saved in it (a blank file is a new game) */
    char name[9];             /* the player's name, ASCII ('?' for a glyph outside it) */
    unsigned hours;
    unsigned minutes;
} CtrSlotInfo;

/* "<dir>/twinembers.sav" for slot 1, "<dir>/twinembers-N.sav" after. False if it does not fit or slot is out of range. */
bool CtrSlots_Path(const char *dir, int slot, char *out, size_t size);
/* The slot chosen last (1 when there is no slot.cfg or it holds nonsense). */
int CtrSlots_Active(const char *dir);
bool CtrSlots_SetActive(const char *dir, int slot);
/* How many slots have a save file. */
int CtrSlots_Existing(const char *dir);
/* Reads what a save file holds (it can be a .bak too). False if the file is missing. */
bool CtrSlots_Info(const char *path, CtrSlotInfo *out);
/* Copies a whole save to `to`, which must not exist (it is never overwritten). */
bool CtrSlots_Copy(const char *from, const char *to);
/* Puts the whole save `copy` in place of `path`. The save that was there is kept as path.before-restore-N
 * (N = 1..9, the first free); with all nine taken nothing is done. */
bool CtrSlots_Restore(const char *path, const char *copy);

#endif
