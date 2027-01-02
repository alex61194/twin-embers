#ifndef CTR_GIFTS_H
#define CTR_GIFTS_H

/*
 * Mystery Gift over the internet: the relay (docs/WL-RELAY-PROTOCOL.md, "Mystery Gift") offers a short list of gifts, a Pokemon or an item each;
 * this file reads that list, checks every entry against what the game can hold, and keeps the ledger of the gifts this save has already taken
 * (so a gift is taken once). Pure C, no game and no sockets: tested on a computer (tests/gifts_test.c, tools/test_gifts.py). Handing a
 * gift to the player is the game's side (3ds_gifts_game.c).
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CTR_GIFT_BYTES 48           /* one gift on the wire */
#define CTR_GIFT_TITLE 36           /* its title, UTF-8 and a NUL */
#define CTR_GIFT_MAX 8              /* gifts in one list */
#define CTR_GIFT_LEDGER_MAX 64      /* gift ids remembered as taken; the oldest is forgotten past that */
#define CTR_GIFT_SPECIES_MAX 411    /* FireRed's species numbers run 1 to 411, but 252 to 276 are unused slots */
#define CTR_GIFT_ITEM_MAX 374       /* FireRed's items run 1 to 374 (ITEMS_COUNT is 375) */

enum { CTR_GIFT_ITEM = 1, CTR_GIFT_POKEMON = 2 };
enum { CTR_GIFT_SHINY = 1 };

typedef struct {
    uint16_t id;                    /* 1 to 65535, the same gift keeps its id */
    uint8_t kind;                   /* CTR_GIFT_ITEM or CTR_GIFT_POKEMON */
    uint8_t flags;                  /* CTR_GIFT_SHINY */
    uint16_t value;                 /* the item or the species */
    uint8_t amount;                 /* how many of the item (1 to 99), or the Pokemon's level (1 to 100) */
    uint16_t held;                  /* the held item of a Pokemon (0 none) */
    char title[CTR_GIFT_TITLE];
} CtrGift;

/* Which gifts this save has taken. A gift counts as taken once the save that holds it has been written: an entry keeps the game's save counter
 * at the moment of the gift, so a player who restarts without saving is offered it again (the counter has not moved), and `fresh` (never stored)
 * keeps it taken for the rest of this run. */
typedef struct {
    uint16_t id;
    uint32_t counter;
    bool fresh;
} CtrGiftTaken;
typedef struct {
    CtrGiftTaken taken[CTR_GIFT_LEDGER_MAX];
    uint8_t count;
} CtrGiftLedger;

/* Whether a species number is one the game has (not 0, not the unused 252 to 276, not past 411), and whether an item number is. */
bool CtrGift_ValidSpecies(unsigned species);
bool CtrGift_ValidItem(unsigned item);
/* Read a GIFT_LIST body (a count and the 48-byte gifts). Entries that fail the checks are skipped, as is everything past CTR_GIFT_MAX; the
 * titles are cut at their NUL and made safe to print (control bytes become spaces). Returns how many gifts were kept (0 for a body that is
 * not a list at all). */
int CtrGift_Decode(const uint8_t *body, size_t len, CtrGift out[CTR_GIFT_MAX]);
/* The ledger is text, `gifts=1:4,7:9` (gift id : save counter), in a file of the caller's per save. `saveCounter` is the counter of the save
 * as it is loaded now. */
bool CtrGift_Taken(const CtrGiftLedger *ledger, uint16_t id, uint32_t saveCounter);
void CtrGift_MarkTaken(CtrGiftLedger *ledger, uint16_t id, uint32_t saveCounter);
void CtrGift_LedgerParse(CtrGiftLedger *ledger, const char *text);                  /* the `gifts=` line out of a file's text, if it has one */
size_t CtrGift_LedgerFormat(const CtrGiftLedger *ledger, char *out, size_t size);   /* "gifts=1:4,7:9\n"; 0 when it does not fit */

#endif
