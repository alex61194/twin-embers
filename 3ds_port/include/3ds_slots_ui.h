#ifndef CTR_SLOTS_UI_H
#define CTR_SLOTS_UI_H

/* Before the game starts: the save-slot screen on the lower screen when L is held at launch or when two or more
 * saves exist. Returns the slot to play (1..CTR_SLOT_COUNT) and remembers it for the next start. The lower
 * screen's console must be up (consoleInit(GFX_BOTTOM)). Leaving through the HOME Menu exits the program. */
int CtrSlotsUi_Choose(const char *dir);

#endif
