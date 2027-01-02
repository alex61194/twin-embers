#ifndef FIRERED_3DS_SETTINGS_H
#define FIRERED_3DS_SETTINGS_H

/* The port's own settings that outlive a session, kept in a small text file on the SD card
 * (sdmc:/3ds/twinembers/settings.cfg, lines of "name=number") and not in the game save, so they
 * travel with the console and never touch the save format. Read once on first use; a missing or
 * damaged file means the defaults (turbo off, auto-run off, EMBERS not chosen, REPEL AGAIN on). Each setter writes the file only when
 * the value changes. */

#include <stddef.h>
#include <stdint.h>

#ifndef CTR_SETTINGS_PATH
#define CTR_SETTINGS_PATH "sdmc:/3ds/twinembers/settings.cfg"
#endif

/* The overworld turbo multiplier that is chosen: 0 (off) or 2..4. */
unsigned CtrSettings_Turbo(void);
void CtrSettings_SetTurbo(unsigned turbo);

/* Whether the RUN toggle (auto-run) is on. */
int CtrSettings_AutoRun(void);
void CtrSettings_SetAutoRun(int on);

/* The EMBERS level the player chose (CTR_EMBERS_*, 0..2), or -1 when none was: the console's default then. */
int CtrSettings_Embers(void);
void CtrSettings_SetEmbers(int level);

/* The lower screen's look (STYLE on the OPTIONS screen): 1 Pokeball (the default), 0 Ascuas. A file with no style= line is the default; the
 * choice of Ascuas is kept as style=0. */
int CtrSettings_Style(void);
void CtrSettings_SetStyle(int style);

/* Whether a Repel that wears off offers to use another (REPEL AGAIN on the OPTIONS screen): on by default. */
int CtrSettings_RepelAgain(void);
void CtrSettings_SetRepelAgain(int on);
/* The COMPANION choice (the OPTIONS screen): 0 none, 1 the first Pokemon walks behind the player, 2 the player is that
 * Pokemon on the map. Off until chosen. */
int CtrSettings_Companion(void);
void CtrSettings_SetCompanion(int mode);
/* The EXP SHARE choice (the OPTIONS screen): 0 the game's own, 1 the whole team shares as if each held an EXP. SHARE,
 * 2 every Pokemon that can still fight gets the full share of one that fought. Off until chosen. */
int CtrSettings_ExpShare(void);
void CtrSettings_SetExpShare(int mode);
int CtrSettings_TmReuse(void);               /* a TM is not used up when it teaches a move (REUSABLE TMS, off by default) */
void CtrSettings_SetTmReuse(int on);
int CtrSettings_Nuzlocke(void);              /* the Nuzlocke rules are on (NUZLOCKE, off by default) */
void CtrSettings_SetNuzlocke(int on);
int CtrSettings_NuzDuplicates(void);          /* Nuzlocke clause: a species already caught does not use the area's catch (off by default) */
void CtrSettings_SetNuzDuplicates(int on);
int CtrSettings_NuzShiny(void);               /* Nuzlocke clause: a shiny does not use the area's catch (off by default) */
void CtrSettings_SetNuzShiny(int on);
int CtrSettings_NuzLevelCap(void);            /* Nuzlocke level caps: no experience at or above the badge's cap (off by default) */
void CtrSettings_SetNuzLevelCap(int on);
int CtrSettings_NuzSet(void);                 /* Nuzlocke: the battle style is Set while the rules are on (off by default) */
void CtrSettings_SetNuzSet(int on);
int CtrSettings_RandomTarget(void);           /* Randomlocke: 0 wild and trainers, 1 wild only, 2 trainers only */
void CtrSettings_SetRandomTarget(int target);
int CtrSettings_RandomNoLegendary(void);      /* Randomlocke: the random species are never legendary (off by default) */
void CtrSettings_SetRandomNoLegendary(int on);
int CtrSettings_WildDensity(void);             /* WILD POKEMON: 0 OFF, 1 FEW, 2 NORMAL, 3 MANY wild Pokemon seen in the overworld (visiblewilds=; OFF by default) */
void CtrSettings_SetWildDensity(int density);
int CtrSettings_WildSilhouette(void);          /* WILD DISPLAY: 1 draws them as silhouettes (wildsil=) */
void CtrSettings_SetWildSilhouette(int on);
int CtrSettings_WildAggro(void);               /* AGGRESSIVE: 0 OFF, 1 RARE 10%, 2 LOW 20%, 3 MODERATE 30%, 4 HIGH 40% of the wilds (wildaggro=) */
void CtrSettings_SetWildAggro(int aggro);
int CtrSettings_Randomlocke(void);           /* wild and trainer Pokemon are random species (RANDOMLOCKE, off by default) */
void CtrSettings_SetRandomlocke(int on);
/* ONLINE ROOM: the private room of a six-digit code instead of the relay's public room. PrivateRoom is on only with a code; RoomCode is
 * the six digits or "" (anything but six digits is no code). */
int CtrSettings_PrivateRoom(void);
void CtrSettings_SetPrivateRoom(int on);
const char *CtrSettings_RoomCode(void);
void CtrSettings_SetRoomCode(const char *code);
/* A private room's code is CTR_ROOM_CODE_DIGITS digits (about 53 bits when chosen at random: the only secret of the room, see docs/WL-RELAY-PROTOCOL.md).
 * RoomCodeOk: exactly that many digits and at least six different ones (the plainest codes, 0000000000000000 or 1212121212121212, are refused, whoever
 * typed them). MakeRoomCode: a code from `n` random bytes (a byte of 250 or more is skipped so that no digit is likelier than another); 0, and `out`
 * untouched, when the bytes run out or what they make is refused: ask for more. An older six-digit code in settings.cfg is dropped when it is read. */
#define CTR_ROOM_CODE_DIGITS 16
int CtrSettings_RoomCodeOk(const char *code);
int CtrSettings_MakeRoomCode(char out[CTR_ROOM_CODE_DIGITS + 1], const uint8_t *random, size_t n);
/* When settings.cfg held a private room's code that is no longer one (an older build's six digits, or a damaged line), Load switches the private
 * room off in the file and RoomCodeDropped is 1 (and kept in the file as roomnote=1) until the player chooses a room again (a new code, or
 * AckRoomCodeDropped): the OPTIONS screen says that online play is in the public room and why. */
int CtrSettings_RoomCodeDropped(void);
void CtrSettings_AckRoomCodeDropped(void);
int CtrSettings_LocalPlay(void);             /* MULTIPLAYER: 1 plays with consoles nearby (the 3DS radio), 0 online through the relay (the default) */
void CtrSettings_SetLocalPlay(int on);
/* DAY/NIGHT, HOUR, TYPE MATCHUP and MOVE DETAILS (the OPTIONS screen), kept here so they outlive a session as the other rows do. DayNight:
 * 0 CLOCK (the default), 1 FIXED, 2 OFF; Hour: FIXED's half hour, 0..47 (24, 12:00, by default); TypeMatchup and MoveDetails: 0 shown (the
 * default), 1 hidden, as the rows count them. Each key is written only when it is not the default. */
int CtrSettings_DayNight(void);
void CtrSettings_SetDayNight(int mode);
int CtrSettings_Hour(void);
void CtrSettings_SetHour(int half);
int CtrSettings_TypeMatchup(void);
void CtrSettings_SetTypeMatchup(int hidden);
int CtrSettings_MoveDetails(void);
/* TEXT SPEED's Instant (textinstant=1, off by default): the save keeps FAST, which every build of the game knows, and this makes it Instant. */
int CtrSettings_TextInstant(void);
void CtrSettings_SetTextInstant(int on);
void CtrSettings_SetMoveDetails(int hidden);
int CtrSettings_FreeHm(void);                /* an HM in the Bag works in the field with no Pokemon that knows it (FREE HMS, off by default) */
void CtrSettings_SetFreeHm(int on);
/* TRUCOS (cheats, a page of OPTIONS): each is a small number kept as cheatN=value, off (0) until chosen, written only when not 0. CTR_CHEAT_CATCH
 * 0/1 every ball catches; SHINY 0..6 the odds (CtrOptions_ShinyOdds); NOENC 0/1 no random encounters; WALLS 0/1 the player walks through walls;
 * EXP 0..3 the experience of a won battle times 1, 2, 4 or 8; PP 0/1 the player's moves never lose PP; FLEE 0/1 running away always works. */
enum { CTR_CHEAT_CATCH, CTR_CHEAT_SHINY, CTR_CHEAT_NOENC, CTR_CHEAT_WALLS, CTR_CHEAT_EXP, CTR_CHEAT_PP, CTR_CHEAT_FLEE, CTR_CHEAT_COUNT };
int CtrSettings_Cheat(int id);
void CtrSettings_SetCheat(int id, int value);       /* the value is clamped to what the cheat has (CtrSettings_CheatMax) */
int CtrSettings_CheatMax(int id);
/* ACHIEVEMENTS (HOME's panel, with the statistics): the ones unlocked, a bit each (see 3ds_achievements.h). They belong to the console's
 * settings, not to a save: a new game keeps them. Unlocking only adds bits. */
unsigned CtrSettings_Achievements(void);
void CtrSettings_UnlockAchievements(unsigned mask);

/* EXTRAS (the two Extras pages of OPTIONS): twelve switches, each off until chosen and kept as extraN=1. The features behind them live in the
 * game patches; a switch that is on with no feature yet behind it does nothing. */
enum { CTR_EXTRA_SPLIT,          /* physical/special by move, as Gen 4 (not by type, as Gen 3) */
       CTR_EXTRA_SORT,           /* SORT buttons in the Bag and the PC boxes */
       CTR_EXTRA_REMATCH,        /* gym leaders and trainers can be fought again (a Vs. Seeker-like item) */
       CTR_EXTRA_HARD,           /* hard mode: stronger trainers, no items in trainer battles */
       CTR_EXTRA_STATS,          /* play statistics (steps, battles, catches, time) */
       CTR_EXTRA_AUTOSAVE,       /* save by itself every few minutes and at a Pokemon Center */
       CTR_EXTRA_SHOT,           /* a screenshot of both screens to the SD card */
       CTR_EXTRA_CATCHRATE,      /* the chance of a catch on the ball button */
       CTR_EXTRA_DAMAGE,         /* the estimated damage range on the move cards */
       CTR_EXTRA_CHARM,          /* a Shiny Charm: better shiny odds */
       CTR_EXTRA_SERVICES,       /* a Pokemon Center's services in the Party menu: nature, egg moves, happiness */
       CTR_EXTRA_MINT,           /* a nature mint from the Celadon Game Corner's prize room, for coins */
       CTR_EXTRA_COUNT };
int CtrSettings_Extra(int id);
void CtrSettings_SetExtra(int id, int on);

/* The look chosen for Red (slot 0), Leaf (1) and the rival Blue (2): the name of a folder of the pack's graphics/gen4/look/ (the
 * Builder's --alt-looks), "" for none: the picture that was there before. Only [a-z0-9_] and 15 characters are kept. */
enum { CTR_LOOK_RED, CTR_LOOK_LEAF, CTR_LOOK_BLUE, CTR_LOOK_SURF, CTR_LOOK_SLOTS };   /* SURF: the Pokemon to surf on, a folder of graphics/gen4/surfmon */
const char *CtrSettings_Look(int slot);
void CtrSettings_SetLook(int slot, const char *id);
/* The ball the battle's ball button last threw (an item number, 0 for none yet): the button starts on it. */
unsigned CtrSettings_LastBall(void);
void CtrSettings_SetLastBall(unsigned item);

#endif
