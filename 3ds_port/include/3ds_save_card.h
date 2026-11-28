#ifndef CTR_SAVE_CARD_INCLUDED
#define CTR_SAVE_CARD_INCLUDED

#include <stdint.h>

/* The save's card on the upper screen while the title's main menu (CONTINUE / NEW GAME) is up: the rows are the lower
 * screen's pills, the upper screen shows what the save holds. main_menu.c fills it (CtrMainMenu_SaveCard), the lower
 * screen's drawing code paints it into a 320x240 picture in the canvas' order (CtrPokeTouch_DrawSaveCard), and the
 * compositor draws that picture over the top screen (CtrVideo_SetSaveCard). Every word comes from the save or FireRed. */
#define CTR_SAVE_CARD_W 320
#define CTR_SAVE_CARD_H 240
#define CTR_SAVE_CARD_TEAM 6

typedef struct {
    char name[32];                      /* the player's name, UTF-8 */
    char place[40];                     /* the map section the save is on, UTF-8 ("" when unknown) */
    char labelPlayer[16], labelTime[16], labelDex[16], labelBadges[16];   /* FireRed's own words for the rows */
    uint16_t hours;
    uint8_t minutes;
    uint8_t badges;                     /* one bit per badge, Boulder first */
    int16_t dex;                        /* caught, or -1 before the Pokedex */
    uint8_t count;                      /* Pokemon in the team */
    uint8_t female;
    uint8_t egg[CTR_SAVE_CARD_TEAM];
    uint16_t species[CTR_SAVE_CARD_TEAM];
    uint32_t personality[CTR_SAVE_CARD_TEAM];
} CtrSaveCard;

/* 1 and the card filled while the main menu with a save is up (its fade in and out included), 0 otherwise. */
int CtrMainMenu_SaveCard(CtrSaveCard *out);
/* Paints the card into `canvas` (CTR_SAVE_CARD_W x CTR_SAVE_CARD_H, column-major from the bottom, as the lower screen). */
void CtrPokeTouch_DrawSaveCard(uint16_t *canvas, const CtrSaveCard *card);
/* The picture the compositor draws over the top screen, NULL for none; a new `generation` uploads it again. */
void CtrVideo_SetSaveCard(const uint16_t *picture, unsigned generation);

#endif
