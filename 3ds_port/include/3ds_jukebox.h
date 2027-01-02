#ifndef CTR_JUKEBOX_H
#define CTR_JUKEBOX_H

/*
 * JUKEBOX (OPTIONS, Extras): every tune of the game to listen to, and every cry. The list is the port's (titles and FireRed's song numbers);
 * the sound itself is the game's (3ds_game_bridge.c): a tune is started as the map music (so the field takes its own tune back by itself
 * when OPTIONS is left) and a cry is played once. Index 0 of the tunes is OFF: the tune the game had before the jukebox comes back.
 */

#define CTR_JUKEBOX_FIRST_SONG 256      /* FireRed's MUS_HEAL: the first tune; the song numbers below it are sound effects */
#define CTR_JUKEBOX_CRIES 386           /* National Pokedex numbers 1 to 386 */

int CtrJukebox_Count(void);             /* the values of the TUNE row: OFF and then every tune */
const char *CtrJukebox_Title(int index);    /* "OFF" for 0; NULL out of range */
int CtrJukebox_Song(int index);         /* FireRed's song number of a value (index >= 1), or 0 */

/* The game's side (3ds_game_bridge.c; a test has its own): start a tune, put the one the game had back (StopTune), play the cry of a National number. */
void CtrJukebox_Play(int song);
void CtrJukebox_Restore(void);
void CtrJukebox_Cry(int national);
int CtrJukebox_CrySpecies(int national);    /* the game's species of a National number, 0 for none */

#endif
