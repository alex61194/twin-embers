/* CENTER SERVICES and NATURE MINT: the patched pokemon.c's own nature change (recipe 0480), with its own substruct order, encryption and checksum,
 * run on a computer by tools/test_nature_change.py. */
#include <stdio.h>
#include <string.h>
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int32_t s32;
typedef u8 bool8;
#define TRUE 1
#define FALSE 0
#define NUM_NATURES 25
#define SHINY_ODDS 8
#define SPECIES_UNOWN 201
#define HIHALF(n) (((n) & 0xFFFF0000) >> 16)
#define LOHALF(n) ((n) & 0xFFFF)
#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
enum { MON_DATA_SPECIES, MON_DATA_IS_EGG, MON_DATA_SANITY_IS_BAD_EGG };

struct PokemonSubstruct0 { u16 words[6]; };
union PokemonSubstruct { struct PokemonSubstruct0 type0, type1, type2, type3; u16 raw[6]; };
struct BoxPokemon { u32 personality, otId; u16 checksum; union { u32 raw[12]; union PokemonSubstruct substructs[4]; } secure; };
struct Pokemon { struct BoxPokemon box; };

static u16 sSpecies = 1;
static u8 sEgg;
static int sStats;
static u32 GetMonData(struct Pokemon *mon, int field)
{
    (void)mon;
    return field == MON_DATA_SPECIES ? sSpecies : field == MON_DATA_IS_EGG ? sEgg : 0;
}
static void CalculateMonStats(struct Pokemon *mon) { (void)mon; sStats++; }
static u8 GetNatureFromPersonality(u32 personality) { return personality % NUM_NATURES; }

/* PRODUCTION */

static int failures;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); failures++; } } while (0)

static u32 sRandom = 0x12345678;
static u32 Next(void)
{
    sRandom = sRandom * 1103515245u + 24691u;
    return sRandom ^ (sRandom >> 13);
}

static u32 Letter(u32 p) { return (((p & 0x3000000) >> 18) | ((p & 0x30000) >> 12) | ((p & 0x300) >> 6) | (p & 3)) % 28; }

static void Fill(struct Pokemon *mon, u32 personality, u32 otId)
{
    memset(mon, 0, sizeof(*mon));
    mon->box.personality = personality;
    mon->box.otId = otId;
    for (int part = 0; part < 4; ++part)
        for (int w = 0; w < 6; ++w)
            GetSubstruct(&mon->box, personality, part)->raw[w] = (u16)(1000 * (part + 1) + w);
    mon->box.checksum = CalculateBoxMonChecksum(&mon->box);
    EncryptBoxMon(&mon->box);
}

static void One(u32 personality, u32 otId, u8 nature, const char *what)
{
    struct Pokemon mon;
    u32 now;
    int stats = sStats;

    Fill(&mon, personality, otId);
    if (!CtrMon_CanSetNature(&mon, nature))
    {
        CHECK(sSpecies == SPECIES_UNOWN && CtrPersonalityShiny(personality, otId), "%s %08x: nature %d refused", what, personality, nature);
        CHECK(!CtrMon_SetNature(&mon, nature) && mon.box.personality == personality, "a refused change leaves the Pokemon");
        return;
    }
    CHECK(CtrMon_SetNature(&mon, nature), "%s: not set", what);
    now = mon.box.personality;
    CHECK(now % NUM_NATURES == nature, "%s %08x: nature %u, wanted %d", what, personality, now % NUM_NATURES, nature);
    CHECK((now & 0xFF) == (personality & 0xFF), "%s %08x -> %08x: gender or ability byte", what, personality, now);
    CHECK(CtrPersonalityShiny(now, otId) == CtrPersonalityShiny(personality, otId), "%s %08x -> %08x: shininess", what, personality, now);
    if (sSpecies == SPECIES_UNOWN)
        CHECK(Letter(now) == Letter(personality), "%s %08x -> %08x: Unown letter", what, personality, now);
    DecryptBoxMon(&mon.box);
    for (int part = 0; part < 4; ++part)
        for (int w = 0; w < 6; ++w)
            CHECK(GetSubstruct(&mon.box, now, part)->raw[w] == 1000 * (part + 1) + w, "%s %08x: part %d word %d lost", what, personality, part, w);
    CHECK(mon.box.checksum == CalculateBoxMonChecksum(&mon.box), "%s: checksum", what);
    CHECK(sStats == stats + 1, "%s: the stats are worked out again", what);
}

int main(void)
{
    for (int i = 0; i < 400; ++i)
    {
        u32 p = Next(), ot = Next(), low = p & 0xFFFF;
        u32 shiny = (((low ^ (ot >> 16) ^ (ot & 0xFFFF) ^ (i % 8)) & 0xFFFF) << 16) | low;

        sSpecies = 1;
        One(p, ot, (u8)(i % NUM_NATURES), "plain");
        One(shiny, ot, (u8)(i % NUM_NATURES), "shiny");
        sSpecies = SPECIES_UNOWN;
        One(p, ot, (u8)((i + 7) % NUM_NATURES), "unown");
        if (i < 40)
            One(shiny, ot, (u8)(i % NUM_NATURES), "shiny unown");
    }
    {
        struct Pokemon mon;

        sSpecies = 1;
        Fill(&mon, 77, 5);
        CHECK(!CtrMon_CanSetNature(&mon, NUM_NATURES), "a nature past the last one");
        sEgg = 1;
        CHECK(!CtrMon_CanSetNature(&mon, 3) && !CtrMon_SetNature(&mon, 3) && mon.box.personality == 77, "an Egg is left alone");
    }
    if (failures) { printf("%d failures\n", failures); return 1; }
    puts("PASS nature change");
    return 0;
}
