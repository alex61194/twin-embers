#ifndef FIRERED_3DS_MOVE_SPLIT_H
#define FIRERED_3DS_MOVE_SPLIT_H

/* PHYSICAL/SPECIAL SPLIT (the Extras page of OPTIONS): with it on, whether a move uses Attack and Defense or Sp. Atk and Sp. Def depends on the
 * move, as in Gen 4, not on its type as in Gen 3. Off, these answer as the game's IS_TYPE_PHYSICAL and IS_TYPE_SPECIAL do. `type` is the type
 * the damage is worked out with (Hidden Power's and Weather Ball's own). The ??? type is neither. */
int CtrMoveSplit_IsPhysical(unsigned move, unsigned type);
int CtrMoveSplit_IsSpecial(unsigned move, unsigned type);

#endif
