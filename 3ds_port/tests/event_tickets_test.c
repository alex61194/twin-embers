/* The Mystic and Aurora Tickets after the League (recipe 0381): the recipe's own functions on a small set of flags and a Key Items pocket.
 * tools/test_event_tickets.py puts them in place of the mark below and runs it. */
#include <stdio.h>
#include <string.h>

typedef unsigned short u16;
enum { FLAG_SYS_GAME_CLEAR = 1, FLAG_FOUGHT_LUGIA, FLAG_FOUGHT_HO_OH, FLAG_FOUGHT_DEOXYS, FLAG_RECEIVED_MYSTIC_TICKET, FLAG_RECEIVED_AURORA_TICKET,
       FLAG_ENABLE_SHIP_NAVEL_ROCK, FLAG_ENABLE_SHIP_BIRTH_ISLAND, FLAGS };
enum { ITEM_MYSTIC_TICKET = 1, ITEM_AURORA_TICKET, ITEMS };

static int sFlags[FLAGS], sBag[ITEMS], sRoom, sPlayback, failures;
#define QL_IS_PLAYBACK_STATE sPlayback
#define CHECK(c, m) do { if (!(c)) { printf("FAIL: %s\n", m); failures++; } } while (0)

static int FlagGet(u16 f) { return sFlags[f]; }
static void FlagSet(u16 f) { sFlags[f] = 1; }
static int CheckBagHasItem(u16 item, u16 n) { return sBag[item] >= n; }
static int AddBagItem(u16 item, u16 n) { if (sRoom <= 0) return 0; sRoom--; sBag[item] += n; return 1; }

/* PRODUCTION */

static void Save(int room)
{
    memset(sFlags, 0, sizeof(sFlags));
    memset(sBag, 0, sizeof(sBag));
    sRoom = room;
    sPlayback = 0;
}

int main(void)
{
    Save(10);
    GiveEventTicketsAfterLeague();
    CHECK(!sBag[1] && !sBag[2], "nothing before the League");
    sFlags[FLAG_SYS_GAME_CLEAR] = 1;
    sPlayback = 1;
    GiveEventTicketsAfterLeague();
    CHECK(!sBag[1] && !sBag[2], "nothing in the quest log's replay");
    sPlayback = 0;
    GiveEventTicketsAfterLeague();
    GiveEventTicketsAfterLeague();
    CHECK(sBag[1] == 1 && sBag[2] == 1, "one of each after it, once");
    CHECK(sFlags[FLAG_ENABLE_SHIP_NAVEL_ROCK] && sFlags[FLAG_ENABLE_SHIP_BIRTH_ISLAND], "the ferry goes to both islands");

    Save(1);
    sFlags[FLAG_SYS_GAME_CLEAR] = 1;
    GiveEventTicketsAfterLeague();
    CHECK(sBag[1] == 1 && !sBag[2] && !sFlags[FLAG_RECEIVED_AURORA_TICKET] && !sFlags[FLAG_ENABLE_SHIP_BIRTH_ISLAND], "a full pocket is not marked as given");
    sRoom = 1;
    GiveEventTicketsAfterLeague();
    CHECK(sBag[1] == 1 && sBag[2] == 1, "and gets it when there is room");

    Save(10);
    sFlags[FLAG_SYS_GAME_CLEAR] = sFlags[FLAG_RECEIVED_MYSTIC_TICKET] = sFlags[FLAG_FOUGHT_DEOXYS] = 1;
    GiveEventTicketsAfterLeague();
    CHECK(!sBag[1] && !sBag[2], "nothing for who had the event's");
    if (!failures)
        puts("PASS event tickets");
    return failures != 0;
}
