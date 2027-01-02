/* The JUKEBOX list (include/3ds_jukebox.h): the titles of the game's 91 tunes, in the order of FireRed's song numbers 256 to 346 (no gaps), which
 * tools/test_jukebox_titles.py checks against the pinned decompilation. The titles are the same in every language, as the game's tunes are. */
#include <stddef.h>

#include "3ds_jukebox.h"

#define SONGS 91

static const char *const kTitle[SONGS] = {
    "Pok\xC3\xA9" "mon Center jingle",   /* 256 */
    "Level up",   /* 257 */
    "Item found",   /* 258 */
    "Evolved",   /* 259 */
    "Badge obtained",   /* 260 */
    "TM/HM obtained",   /* 261 */
    "Berry obtained",   /* 262 */
    "Evolution begins",   /* 263 */
    "Evolution",   /* 264 */
    "Gym Leader battle (Hoenn)",   /* 265 */
    "Trainer battle (Hoenn)",   /* 266 */
    "Pok\xC3\xA9" "mon Trainer School",   /* 267 */
    "Slots jackpot",   /* 268 */
    "Slots win",   /* 269 */
    "Move forgotten",   /* 270 */
    "Too bad",   /* 271 */
    "Follow me",   /* 272 */
    "Game Corner",   /* 273 */
    "Rocket Hideout",   /* 274 */
    "Gym",   /* 275 */
    "Jigglypuff's song",   /* 276 */
    "Intro battle",   /* 277 */
    "Title screen",   /* 278 */
    "Cinnabar Island",   /* 279 */
    "Lavender Town",   /* 280 */
    "Healing (unused)",   /* 281 */
    "Cycling",   /* 282 */
    "Team Rocket appears",   /* 283 */
    "Girl appears",   /* 284 */
    "Boy appears",   /* 285 */
    "Hall of Fame",   /* 286 */
    "Viridian Forest",   /* 287 */
    "Mt. Moon",   /* 288 */
    "Pok\xC3\xA9" "mon Mansion",   /* 289 */
    "Credits",   /* 290 */
    "Route 1",   /* 291 */
    "Route 24",   /* 292 */
    "Route 3",   /* 293 */
    "Route 11",   /* 294 */
    "Victory Road",   /* 295 */
    "Gym Leader battle",   /* 296 */
    "Trainer battle",   /* 297 */
    "Wild battle",   /* 298 */
    "Champion battle",   /* 299 */
    "Pallet Town",   /* 300 */
    "Oak's Lab",   /* 301 */
    "Professor Oak",   /* 302 */
    "Pok\xC3\xA9" "mon Center",   /* 303 */
    "S.S. Anne",   /* 304 */
    "Surfing",   /* 305 */
    "Pok\xC3\xA9" "mon Tower",   /* 306 */
    "Silph Co.",   /* 307 */
    "Fuchsia City",   /* 308 */
    "Celadon City",   /* 309 */
    "Trainer victory",   /* 310 */
    "Wild victory",   /* 311 */
    "Gym Leader victory",   /* 312 */
    "Vermilion City",   /* 313 */
    "Pewter City",   /* 314 */
    "Rival appears",   /* 315 */
    "Rival leaves",   /* 316 */
    "Pok\xC3\xA9" "dex rating",   /* 317 */
    "Key item obtained",   /* 318 */
    "Caught (intro)",   /* 319 */
    "Photo",   /* 320 */
    "Game Freak",   /* 321 */
    "Pok\xC3\xA9" "mon caught",   /* 322 */
    "New game: instructions",   /* 323 */
    "New game: intro",   /* 324 */
    "New game: leaving",   /* 325 */
    "Pok\xC3\xA9" "mon Jump",   /* 326 */
    "Union Room",   /* 327 */
    "Cable Club",   /* 328 */
    "Mystery Gift",   /* 329 */
    "Berry picking",   /* 330 */
    "Sevii caves",   /* 331 */
    "Teachy TV show",   /* 332 */
    "Sevii routes",   /* 333 */
    "Sevii dungeons",   /* 334 */
    "Islands 1 to 3",   /* 335 */
    "Islands 4 and 5",   /* 336 */
    "Islands 6 and 7",   /* 337 */
    "Pok\xC3\xA9" " Flute",   /* 338 */
    "Deoxys battle",   /* 339 */
    "Mewtwo battle",   /* 340 */
    "Legendary battle",   /* 341 */
    "Gym Leader appears",   /* 342 */
    "Deoxys appears",   /* 343 */
    "Trainer Tower",   /* 344 */
    "Pallet Town (slow)",   /* 345 */
    "Teachy TV menu",   /* 346 */
};

int CtrJukebox_Count(void)
{
    return SONGS + 1;
}

const char *CtrJukebox_Title(int index)
{
    if (index == 0)
        return "OFF";
    return index >= 1 && index <= SONGS ? kTitle[index - 1] : NULL;
}

int CtrJukebox_Song(int index)
{
    return index >= 1 && index <= SONGS ? CTR_JUKEBOX_FIRST_SONG + index - 1 : 0;
}
