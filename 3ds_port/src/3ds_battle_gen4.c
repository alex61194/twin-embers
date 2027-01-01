/* HeartGold's battle sprites in place of FireRed's (see include/3ds_battle_gen4.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "3ds_battle_gen4.h"
#include "3ds_data.h"
#include "3ds_log.h"
#include "3ds_video.h"

#define BATTLERS 4
#define HEADER 72

typedef struct {
    bool active;
    float pivotY;
    uint8_t tiles[CTR_GEN4_PICTURE];
} Battler;

static Battler sBattlers[BATTLERS];

/* A trainer's picture (CtrGen4_LoadTrainer): matched by the tiles and palette of FireRed's picture. */
typedef struct {
    bool active;
    unsigned pic, tileNum, paletteNum;
    Battler shown;
} Trainer;

static Trainer sTrainers[BATTLERS];
#define TRAINER_HEADER 40

/* The player's backs (CtrGen4_BackPalette): each read once, its frames as tiles. */
#define BACKS 2
#define BACK_FRAMES_MAX 8
typedef struct {
    bool tried, ok, placed;
    unsigned frames;
    uint16_t palette[16];
    float pivotY;
    int bottom;                     /* the first frame's lowest row, -1 if empty */
    uint8_t (*tiles)[CTR_GEN4_BACK_PICTURE];
} Back;

static Back sBacks[BACKS];
static int FireBottom(const uint8_t *pic);

/* The alternative looks (the Builder's --alt-looks: graphics/gen4/look/<look>/<sheet>): the player chooses one for each of Red,
 * Leaf and the rival Blue (settings.cfg, the OPTIONS' ASPECTO). A look that lacks a sheet, or none chosen, keeps the picture
 * that was in use before (the Builder's Ash and Green, or FireRed's own). The pictures already read are dropped, when the
 * choice changes, at the next time one is asked for. */
enum { LOOK_RED, LOOK_LEAF, LOOK_BLUE, LOOK_SURF };
extern const char *CtrSettings_Look(int slot);
static bool sLooksDirty;

static const char *LookId(int slot)
{
    const char *id = CtrSettings_Look(slot);

    return id && id[0] ? id : NULL;
}

/* The look's entry for `name` ("walk", "back.bin"...: the file's name in the look's folder) as the slot has it, when it is
 * in the pack. */
static bool LookPath(int slot, const char *name, char *path, size_t size)
{
    const char *id = LookId(slot);
    uint32_t bytes;

    if (!id)
        return false;
    snprintf(path, size, "graphics/gen4/look/%s/%s", id, name);
    return CtrData_Size(path, &bytes);
}

/* The slot and sheet a person's graphics id draws: Red's 0-6 and Leaf's 7-13 (walk, bike, surf, field move, fishing, field move
 * again, Vs. Seeker bike), the Fly birds 250 and 251, and Blue 72 (his first frames are the walking ones). */
static bool LookNpcPath(unsigned gfx, char *path, size_t size)
{
    static const char *const kSheet[7] = {"walk.bin", "bike.bin", "surf.bin", "fieldMove.bin", "fishing.bin", "fieldMove.bin",
                                          "vsSeekerBike.bin"};

    if (gfx <= 6)
        return LookPath(LOOK_RED, kSheet[gfx], path, size);
    if (gfx <= 13)
        return LookPath(LOOK_LEAF, kSheet[gfx - 7], path, size);
    if (gfx == 250 || gfx == 251)
        return LookPath(gfx == 250 ? LOOK_RED : LOOK_LEAF, "flyBird.bin", path, size);
    if (gfx == 72)
        return LookPath(LOOK_BLUE, "walk.bin", path, size);
    if (gfx == CTR_NPC_SURFBLOB)
    {
        const char *id = LookId(LOOK_SURF);
        uint32_t bytes;

        if (!id)
            return false;
        snprintf(path, size, "graphics/gen4/surfmon/%s/blob.bin", id);
        return CtrData_Size(path, &bytes);
    }
    return false;
}

/* The slot of a trainer picture (Red's 135, Leaf's 136, the rival's early, late and champion ones), or -1. */
static int LookTrainerSlot(unsigned trainerPic)
{
    return trainerPic == 135 ? LOOK_RED : trainerPic == 136 ? LOOK_LEAF
         : trainerPic == 106 || trainerPic == 124 || trainerPic == 125 ? LOOK_BLUE : -1;
}

static void NpcDropAll(void);
static void SwapsDropAll(void);

static void LooksFlush(void)
{
    if (!sLooksDirty)
        return;
    sLooksDirty = false;
    NpcDropAll();
    SwapsDropAll();
    for (unsigned pic = 0; pic < BACKS; ++pic)
    {
        free(sBacks[pic].tiles);
        sBacks[pic] = (Back){0};
    }
}

void CtrGen4_LooksChanged(void)
{
    sLooksDirty = true;
}

/* A key's pack entry: graphics/gen4/battle/NNN.bin, or NNN_FF.bin for Unown's letters B to ? (form 1-27). */
static bool KeyPath(unsigned key, char *path, size_t size)
{
    unsigned dex = key & 511, form = key >> 9;

    if (dex < 1 || dex > 386 || (form && !(dex == 201 && form <= 27) && !(dex == 351 && form <= 3)))
        return false;
    if (form)
        snprintf(path, size, "graphics/gen4/battle/%03u_%02u.bin", dex, form);
    else
        snprintf(path, size, "graphics/gen4/battle/%03u.bin", dex);
    return true;
}

/* Spinda's spots (spinda.bin, gen4_sprites.py): read once and kept. */
#define SPINDA_DEX 327
static uint8_t *sSpinda;
static uint32_t sSpindaSize, sSpindaPersonality;
static bool sSpindaTried;

void CtrGen4_SpindaPersonality(uint32_t personality)
{
    sSpindaPersonality = personality;
}

/* A picture as shown: Spinda's front one with this personality's spots (HeartGold's RawChardata_PlaceSpindaSpots
 * on its first frame: each spot moved by one byte of the personality, a spot pixel of colour 1-3 made 6-8), any
 * other the entry's own. */
static const uint8_t *Shown(const uint8_t *linear, unsigned key, bool back)
{
    static uint8_t spotted[CTR_GEN4_PICTURE];

    if (back || key != SPINDA_DEX)
        return linear;
    if (!sSpindaTried)
    {
        sSpindaTried = true;
        sSpinda = CtrData_Load("graphics/gen4/spinda.bin", &sSpindaSize);
        if (sSpinda && (sSpindaSize < 4 || memcmp(sSpinda, "G4P1", 4)))
        {
            CtrLog_Write(CTR_LOG_GAME, "GEN4 spinda.bin: wrong kind");
            free(sSpinda);
            sSpinda = NULL;
        }
    }
    if (!sSpinda)
        return linear;
    memcpy(spotted, linear, sizeof(spotted));
    uint32_t pid = sSpindaPersonality, at = 4;
    for (int spot = 0; spot < 4; ++spot, pid >>= 8)
    {
        if (at >= sSpindaSize)
            break;
        unsigned count = sSpinda[at++];
        for (unsigned j = 0; j < count && at + 1 < sSpindaSize; ++j, at += 2)
        {
            int x = sSpinda[at] + (int)(pid & 0x0F) - 8, y = sSpinda[at + 1] + (int)((pid & 0xF0) >> 4) - 8;
            if (x < 0 || x >= CTR_GEN4_SIZE || y < 0 || y >= CTR_GEN4_SIZE)
                continue;
            uint8_t *byte = &spotted[y * (CTR_GEN4_SIZE / 2) + x / 2];
            unsigned shift = (x & 1) * 4, index = (*byte >> shift) & 15;
            if (index >= 1 && index <= 3)
                *byte = (uint8_t)(*byte + (5 << shift));
        }
    }
    return spotted;
}

/* The lowest row of a 64x64 FireRed picture (8x8 tiles, eight to a row) with a pixel in it, or -1. */
static int FireBottom(const uint8_t *pic)
{
    for (int y = 63; y >= 0; --y)
        for (int tx = 0; tx < 8; ++tx)
        {
            const uint8_t *row = pic + ((y / 8) * 8 + tx) * 32 + (y % 8) * 4;
            if (row[0] | row[1] | row[2] | row[3])
                return y;
        }
    return -1;
}

/* The same for an 80x80 picture in rows of 40 bytes. */
static int Gen4Bottom(const uint8_t *linear)
{
    for (int y = CTR_GEN4_SIZE - 1; y >= 0; --y)
        for (int x = 0; x < CTR_GEN4_SIZE / 2; ++x)
            if (linear[y * (CTR_GEN4_SIZE / 2) + x])
                return y;
    return -1;
}

static bool Match(unsigned attr2, CtrGen4Obj *out)
{
    for (unsigned b = 0; b < BATTLERS; ++b)
    {
        if (!sBattlers[b].active)
            continue;
        int oam = CtrGen4_SpriteOam(b);
        if (oam < 0 || (attr2 & 1023) != ((unsigned)oam & 1023) || (attr2 >> 12) != ((unsigned)oam >> 12))
            continue;
        out->slot = b;
        out->tiles = sBattlers[b].tiles;
        out->side = CTR_GEN4_TILES;
        out->pivotX = CTR_GEN4_SIZE / 2.0f;
        out->pivotY = sBattlers[b].pivotY;
        out->scale = CTR_GEN4_SCALE;
        return true;
    }
    for (unsigned b = 0; b < BATTLERS; ++b)
    {
        unsigned pic = 0, frame = 0;
        const void *fire = NULL;
        int oam = CtrGen4_BackSprite(b, &pic, &frame, &fire);
        if (oam < 0 || pic >= BACKS || (attr2 & 1023) != ((unsigned)oam & 1023) || (attr2 >> 12) != ((unsigned)oam >> 12))
            continue;
        Back *back = &sBacks[pic];
        if (!back->ok || frame >= back->frames)
            continue;
        if (!back->placed && fire)
        {
            /* Where the first frame stands: its lowest row on FireRed's, as for the Pokemon. */
            int bottom = FireBottom(fire);
            back->pivotY = bottom >= 0 && back->bottom >= 0 ? (back->bottom + 1) - (bottom + 1 - 32) / CTR_GEN4_SCALE
                                                           : CTR_GEN4_BACK_SIZE / 2.0f;
            back->placed = true;
        }
        out->slot = CTR_GEN4_BACK_SLOT(b);
        out->tiles = back->tiles[frame];
        out->side = CTR_GEN4_BACK_TILES;
        out->pivotX = CTR_GEN4_BACK_SIZE / 2.0f;
        out->pivotY = back->placed ? back->pivotY : CTR_GEN4_BACK_SIZE / 2.0f;
        out->scale = CTR_GEN4_SCALE;
        return true;
    }
    for (unsigned b = 0; b < BATTLERS; ++b)
    {
        const Trainer *trainer = &sTrainers[b];
        if (!trainer->active || (attr2 & 1023) != trainer->tileNum || (attr2 >> 12) != trainer->paletteNum)
            continue;
        out->slot = CTR_GEN4_TRAINER_SLOT(b);
        out->tiles = trainer->shown.tiles;
        out->side = CTR_GEN4_TILES;
        out->pivotX = CTR_GEN4_SIZE / 2.0f;
        out->pivotY = trainer->shown.pivotY;
        out->scale = CTR_GEN4_SCALE;
        return true;
    }
    return false;
}

/* The species' pack entry, read once and kept while the same species is asked for again (a screen asks for its
 * picture and its palette one after the other). */
static uint8_t *sEntryData;
static uint32_t sEntrySize;
static unsigned sEntryDex;

static const uint8_t *Entry(unsigned nationalDex)
{
    char path[40];
    if (!KeyPath(nationalDex, path, sizeof(path)))
        return NULL;
    if (sEntryData && sEntryDex == nationalDex)
        return sEntryData;
    free(sEntryData);
    sEntryData = NULL;
    sEntryDex = 0;
    uint8_t *entry = CtrData_Load(path, &sEntrySize);
    if (!entry)
        return NULL;
    bool pair = sEntrySize >= 8 && (entry[4] & 1);
    if (sEntrySize < 4 || memcmp(entry, "G4B1", 4) || sEntrySize != HEADER + (pair ? 4u : 2u) * CTR_GEN4_PICTURE)
    {
        CtrLog_Write(CTR_LOG_GAME, "GEN4 %s: wrong size or kind", path);
        free(entry);
        return NULL;
    }
    sEntryData = entry;
    sEntryDex = nationalDex;
    return entry;
}

static const uint8_t *Picture(const uint8_t *entry, bool back, bool female)
{
    bool pair = entry[4] & 1;
    return entry + HEADER + ((female && pair) ? 2 : 0) * CTR_GEN4_PICTURE + (back ? CTR_GEN4_PICTURE : 0);
}

bool CtrGen4_Picture80(unsigned nationalDex, bool back, bool female, uint8_t out[CTR_GEN4_PICTURE])
{
    const uint8_t *entry = Entry(nationalDex);
    if (!entry)
        return false;
    memcpy(out, Shown(Picture(entry, back, female), nationalDex, back), CTR_GEN4_PICTURE);
    return true;
}

/* How much of the box [start, start + 5) (quarters of a source pixel) lies over source pixel `s`, which is [4s, 4s + 4). */
static unsigned Overlap5(unsigned start, unsigned s)
{
    unsigned lo = start > 4 * s ? start : 4 * s, hi = start + 5 < 4 * s + 4 ? start + 5 : 4 * s + 4;

    return hi > lo ? hi - lo : 0;
}

bool CtrGen4_Picture64(unsigned nationalDex, bool back, bool female, uint8_t out[0x800])
{
    const uint8_t *entry = Entry(nationalDex);
    if (!entry)
        return false;
    const uint8_t *linear = Shown(Picture(entry, back, female), nationalDex, back);
    memset(out, 0, 0x800);
    /* 80 down to 64 (each destination pixel is 1.25 of the source's): the index that covers most of its box, the colours (not the clear
     * ones) counting half as much again so that a thin outline stays; the source's pixel under its centre decides a tie. Taking the nearest
     * pixel left every fifth row and column out, and the pictures read broken. */
    for (unsigned y = 0; y < 64; ++y)
        for (unsigned x = 0; x < 64; ++x)
        {
            unsigned weight[16] = {0}, best = 0, bestWeight = 0, centre;
            unsigned cx = (2 * x + 1) * CTR_GEN4_SIZE / 128, cy = (2 * y + 1) * CTR_GEN4_SIZE / 128;
            unsigned x0 = 5 * x, y0 = 5 * y;

            for (unsigned sy = y0 / 4; sy <= (y0 + 4) / 4 && sy < CTR_GEN4_SIZE; ++sy)
            {
                unsigned oy = Overlap5(y0, sy);

                for (unsigned sx = x0 / 4; sx <= (x0 + 4) / 4 && sx < CTR_GEN4_SIZE; ++sx)
                {
                    uint8_t pair = linear[sy * (CTR_GEN4_SIZE / 2) + sx / 2];
                    unsigned index = (sx & 1) ? pair >> 4 : pair & 15;

                    weight[index] += Overlap5(x0, sx) * oy * (index ? 3 : 2);
                }
            }
            centre = linear[cy * (CTR_GEN4_SIZE / 2) + cx / 2];
            centre = (cx & 1) ? centre >> 4 : centre & 15;
            best = centre;
            bestWeight = weight[centre];
            for (unsigned k = 0; k < 16; ++k)
                if (weight[k] > bestWeight)
                {
                    best = k;
                    bestWeight = weight[k];
                }
            out[((y / 8) * 8 + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2] |= (uint8_t)(best << ((x & 1) * 4));
        }
    return true;
}

bool CtrGen4_Palette(unsigned nationalDex, bool shiny, uint16_t palette[16])
{
    const uint8_t *entry = Entry(nationalDex);
    if (!entry)
        return false;
    memcpy(palette, entry + (shiny ? 40 : 8), 32);
    return true;
}

/* An 80x80 picture in rows of 40 bytes into `shown`: the GBA's 8x8 tiles, ten to a row, and the picture row on the
 * 64x64 box's centre so that it stands where FireRed's picture `firePic` stood. */
/* Rows of side * 4 bytes to the GBA's 8x8 tiles, `side` to a row. */
static void Tiles(uint8_t *tiles, const uint8_t *linear, unsigned side)
{
    for (unsigned ty = 0; ty < side; ++ty)
        for (unsigned tx = 0; tx < side; ++tx)
            for (unsigned r = 0; r < 8; ++r)
                memcpy(tiles + ((ty * side + tx) * 8 + r) * 4, linear + (ty * 8 + r) * side * 4 + tx * 4, 4);
}

static void Place(Battler *shown, const uint8_t *linear, const void *firePic)
{
    Tiles(shown->tiles, linear, CTR_GEN4_TILES);
    /* Standing where FireRed's picture stood, centred across: the picture's lowest row ends on the box row where
     * FireRed's ends. The box's centre (row 32) shows picture row pivotY; a picture row is SCALE box rows. */
    int fire = FireBottom(firePic), gen4 = Gen4Bottom(linear);
    shown->pivotY = fire >= 0 && gen4 >= 0 ? (gen4 + 1) - (fire + 1 - 32) / CTR_GEN4_SCALE : CTR_GEN4_SIZE / 2.0f;
}

bool CtrGen4_Load(unsigned battler, unsigned nationalDex, bool back, bool female, bool shiny,
                  const void *firePic, uint16_t palette[16])
{
    if (battler >= BATTLERS)
        return false;
    sBattlers[battler].active = false;
    char path[40];
    if (!KeyPath(nationalDex, path, sizeof(path)))
        return false;
    uint32_t size = 0;
    uint8_t *entry = CtrData_Load(path, &size);
    if (!entry)
        return false;
    bool pair = size >= 8 && (entry[4] & 1);
    if (size < 4 || memcmp(entry, "G4B1", 4) || size != HEADER + (pair ? 4u : 2u) * CTR_GEN4_PICTURE)
    {
        CtrLog_Write(CTR_LOG_GAME, "GEN4 %s: wrong size or kind", path);
        free(entry);
        return false;
    }
    const uint8_t *linear = Shown(entry + HEADER + ((female && pair) ? 2 : 0) * CTR_GEN4_PICTURE
                                  + (back ? CTR_GEN4_PICTURE : 0), nationalDex, back);
    memcpy(palette, entry + (shiny ? 40 : 8), 32);
    Place(&sBattlers[battler], linear, firePic);
    sBattlers[battler].active = true;
    free(entry);
    CtrVideo_SetObjOverride(Match);
    return true;
}

bool CtrGen4_LoadTrainer(unsigned battler, unsigned trainerPic, const void *firePic, unsigned tileNum,
                         unsigned paletteNum, uint16_t palette[16])
{
    if (battler >= BATTLERS)
        return false;
    Trainer *trainer = &sTrainers[battler];
    trainer->active = false;
    if (trainerPic > 999 || tileNum > 1023 || paletteNum > 15)
        return false;
    char path[64];
    int slot = LookTrainerSlot(trainerPic);
    LooksFlush();
    if (slot < 0 || !LookPath(slot, "front.bin", path, sizeof(path)))
        snprintf(path, sizeof(path), "graphics/gen4/trainer/%03u.bin", trainerPic);
    uint32_t size = 0;
    uint8_t *entry = CtrData_Load(path, &size);
    if (!entry)
        return false;
    if (size != TRAINER_HEADER + CTR_GEN4_PICTURE || memcmp(entry, "G4T1", 4))
    {
        CtrLog_Write(CTR_LOG_GAME, "GEN4 %s: wrong size or kind", path);
        free(entry);
        return false;
    }
    memcpy(palette, entry + 8, 32);
    Place(&trainer->shown, entry + TRAINER_HEADER, firePic);
    trainer->pic = trainerPic;
    trainer->tileNum = tileNum;
    trainer->paletteNum = paletteNum;
    trainer->active = true;
    free(entry);
    CtrVideo_SetObjOverride(Match);
    return true;
}

bool CtrGen4_BackPalette(unsigned backPic, uint16_t palette[16])
{
    if (backPic >= BACKS)
        return false;
    LooksFlush();
    Back *back = &sBacks[backPic];
    if (!back->tried)
    {
        back->tried = true;
        char path[64];
        if (!LookPath(backPic == 0 ? LOOK_RED : LOOK_LEAF, "back.bin", path, sizeof(path)))
            snprintf(path, sizeof(path), "graphics/gen4/back/%03u.bin", backPic);
        uint32_t size = 0;
        uint8_t *entry = CtrData_Load(path, &size);
        if (!entry)
            return false;
        unsigned frames = size >= 8 ? entry[4] : 0;
        if (size < 8 || memcmp(entry, "G4K2", 4) || !frames || frames > BACK_FRAMES_MAX || entry[5] != CTR_GEN4_BACK_SIZE
            || size != TRAINER_HEADER + frames * CTR_GEN4_BACK_PICTURE)
        {
            CtrLog_Write(CTR_LOG_GAME, "GEN4 %s: wrong size or kind", path);
            free(entry);
            return false;
        }
        back->tiles = malloc(frames * sizeof(*back->tiles));
        if (!back->tiles)
        {
            free(entry);
            return false;
        }
        memcpy(back->palette, entry + 8, 32);
        for (unsigned f = 0; f < frames; ++f)
            Tiles(back->tiles[f], entry + TRAINER_HEADER + f * CTR_GEN4_BACK_PICTURE, CTR_GEN4_BACK_TILES);
        back->bottom = -1;
        for (unsigned i = 0; i < CTR_GEN4_BACK_PICTURE; ++i)
            if (entry[TRAINER_HEADER + i])
                back->bottom = (int)(i / (CTR_GEN4_BACK_SIZE / 2));
        back->frames = frames;
        back->ok = true;
        free(entry);
    }
    if (!back->ok)
        return false;
    memcpy(palette, back->palette, 32);
    CtrVideo_SetObjOverride(Match);
    return true;
}

void CtrGen4_DropTrainer(unsigned trainerPic)
{
    for (unsigned b = 0; b < BATTLERS; ++b)
        if (sTrainers[b].pic == trainerPic)
            sTrainers[b].active = false;
}

bool CtrGen4_GbaPicture(unsigned battler, uint8_t out[0x800])
{
    if (battler >= BATTLERS || !sBattlers[battler].active)
        return false;
    const uint8_t *tiles = sBattlers[battler].tiles;
    memset(out, 0, 0x800);
    /* Each box pixel takes the picture pixel under its centre, as the sprite draws it (Match: the box centre on
     * the picture's pivot, a picture pixel SCALE box pixels). */
    for (int by = 0; by < 64; ++by)
    {
        float py = sBattlers[battler].pivotY + (by + 0.5f - 32) / CTR_GEN4_SCALE;
        if (py < 0 || py >= CTR_GEN4_SIZE)
            continue;
        for (int bx = 0; bx < 64; ++bx)
        {
            float px = CTR_GEN4_SIZE / 2.0f + (bx + 0.5f - 32) / CTR_GEN4_SCALE;
            if (px < 0 || px >= CTR_GEN4_SIZE)
                continue;
            unsigned x = (unsigned)px, y = (unsigned)py;
            uint8_t pair = tiles[((y / 8) * CTR_GEN4_TILES + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2];
            unsigned index = (x & 1) ? pair >> 4 : pair & 15;
            out[((by / 8) * 8 + bx / 8) * 32 + (by % 8) * 4 + (bx % 8) / 2] |= (uint8_t)(index << ((bx & 1) * 4));
        }
    }
    return true;
}

/* icons.bin (builder/firered3ds_builder/gen4_sprites.py): header, six palettes, an index an icon, the tiles. */
#define ICONS_HEADER 200
#define ICON_BYTES 1024
#define ICON_PALETTES 6
#include "3ds_shiny_icon_map.h"

static uint8_t *sIcons;
static unsigned sIconCount, sIconPalettes, sIconTiles;
static bool sIconsTried;

static bool LoadIcons(void)
{
    if (sIconsTried)
        return sIcons != NULL;
    sIconsTried = true;
    uint32_t size = 0;
    uint8_t *entry = CtrData_Load("graphics/gen4/icons.bin", &size);
    if (!entry)
        return false;
    unsigned count = size >= 8 ? (unsigned)(entry[4] | entry[5] << 8) : 0;
    unsigned palettes = size >= 8 ? (unsigned)(entry[6] | entry[7] << 8) : 0;
    unsigned tiles = ICONS_HEADER + ((count + 3) & ~3u);
    if (size < 8 || memcmp(entry, "G4I1", 4) || !palettes || palettes > ICON_PALETTES
        || size != tiles + count * ICON_BYTES)
    {
        CtrLog_Write(CTR_LOG_GAME, "GEN4 icons.bin: wrong size or kind");
        free(entry);
        return false;
    }
    for (unsigned i = 0; i < count; ++i)
        if (entry[ICONS_HEADER + i] >= palettes)
        {
            CtrLog_Write(CTR_LOG_GAME, "GEN4 icons.bin: icon %u has no palette", i);
            free(entry);
            return false;
        }
    sIcons = entry;
    sIconCount = count;
    sIconPalettes = palettes;
    sIconTiles = tiles;
    return true;
}

const uint8_t *CtrGen4_IconTiles(int key)
{
    if (key < 0 || !LoadIcons() || (unsigned)key >= sIconCount)
        return NULL;
    return sIcons + sIconTiles + (unsigned)key * ICON_BYTES;
}

int CtrGen4_IconPalette(int key)
{
    if (key < 0 || !LoadIcons() || (unsigned)key >= sIconCount)
        return -1;
    return sIcons[ICONS_HEADER + key];
}

const uint16_t *CtrGen4_IconPaletteData(unsigned index)
{
    if (!LoadIcons() || index >= sIconPalettes)
        return NULL;
    return (const uint16_t *)(sIcons + 8 + index * 32);
}

/* A colour's lightness as the eye weighs its channels, 0-248. */
static int Luma(uint16_t c)
{
    return (c & 31) * 2 + (c >> 5 & 31) * 5 + (c >> 10 & 31);
}

bool CtrGen4_IconShiny(int key, uint16_t palette[16])
{
    static struct { int key; uint16_t palette[16]; } kept[32];      /* a box asks for the same ones again and again */
    uint16_t normal[16], shiny[16];

    if (key < 1 || key >= (int)(sizeof(kShinyIconMap) / sizeof(kShinyIconMap[0])) || CtrGen4_IconPalette(key) < 0)
        return false;                       /* FireRed's icons are drawn otherwise: they keep their colours */
    unsigned slot = (unsigned)key % 32;
    if (kept[slot].key != key)
    {
        unsigned entry = key > 386 ? 201u | (unsigned)(key - 386) << 9 : (unsigned)key;

        if (!CtrGen4_Palette(entry, false, normal) || !CtrGen4_Palette(entry, true, shiny))
            return false;
        memcpy(kept[slot].palette, CtrGen4_IconPaletteData((unsigned)CtrGen4_IconPalette(key)), 32);
        for (int i = 1; i < 16; ++i)
        {
            unsigned from = kShinyIconMap[key][i / 2] >> (i & 1) * 4 & 15;
            if (!from)
                continue;
            /* The shiny colour, as much lighter or darker as the icon's was than the picture's. */
            int shade = (Luma(kept[slot].palette[i]) - Luma(normal[from])) / 10, out = 0;
            for (int bit = 0; bit < 15; bit += 5)
            {
                int c = (shiny[from] >> bit & 31) + shade;
                out |= (c < 0 ? 0 : c > 31 ? 31 : c) << bit;
            }
            kept[slot].palette[i] = (uint16_t)out;
        }
        kept[slot].key = key;
    }
    memcpy(palette, kept[slot].palette, 32);
    return true;
}

void CtrGen4_Drop(unsigned battler)
{
    if (battler < BATTLERS)
        sBattlers[battler].active = false;
}

void CtrGen4_DropAll(void)
{
    for (unsigned b = 0; b < BATTLERS; ++b)
    {
        sBattlers[b].active = false;
        sTrainers[b].active = false;
    }
}

void CtrGen4_EraseFrom(unsigned battler, unsigned boxRow)
{
    if (battler >= BATTLERS || !sBattlers[battler].active)
        return;
    float row = sBattlers[battler].pivotY + ((float)boxRow - 32) / CTR_GEN4_SCALE;
    int from = row < 0 ? 0 : (int)(row + 0.5f);
    uint8_t *tiles = sBattlers[battler].tiles;
    for (int y = from; y < CTR_GEN4_SIZE; ++y)
        for (unsigned tx = 0; tx < CTR_GEN4_TILES; ++tx)
            memset(tiles + (((unsigned)y / 8 * CTR_GEN4_TILES + tx) * 8 + (unsigned)y % 8) * 4, 0, 4);
}

/* The battle backgrounds (CtrBattleBg_Load): a scene's entry read once and kept while the same one is asked for again (a
 * battle loads its tiles, map and palette one after the other). The scene is the HD painting of the place when the pack
 * has them (graphics/gen4/hd/, the Builder's local test tool): its environment is what the map table says for the map
 * the player is on, the water one for a battle on the water, by night when the night is on; else the terrain's own
 * (graphics/gen4/bg/). */
#define BG_TERRAINS 20
#define BG_HEADER 40
#define BG_CHAR_BYTES 16384
#define BG_MAP_BYTES 4096
#define BG_TILES_MAX 512
#define BG_TERRAIN_UNDERWATER 3
#define BG_TERRAIN_WATER 4
#define BG_TERRAIN_POND 5
#define BG_TERRAIN_LINK 10
#define HD_NONE 255
#define HD_MAP_ENTRY 4

static struct {
    bool tried;
    unsigned key, tiles;
    uint8_t *entry;
} sBg;

static struct {
    bool tried;
    unsigned count;
    uint8_t *table;     /* b"G4M1", u16 count, then (u16 map, u8 environment, u8 water environment) sorted by map */
} sHd;

/* The scene at the 3DS's own resolution (graphics/gen4/hdn/NNN.bin: b"G4H1", u16 width, u16 height, then the picture as
 * RGB565, row by row): while it is the scene, BG3 is left empty and the video code draws the picture behind the layers
 * (CtrBattleBackdrop, 3ds_video.c). */
static struct {
    bool active;
    unsigned generation;
    uint8_t *data;
} sBackdrop;

const uint16_t *CtrBattleBackdrop(unsigned *generation)
{
    if (!sBackdrop.active)
        return NULL;
    *generation = sBackdrop.generation;
    return (const uint16_t *)(const void *)(sBackdrop.data + CTR_BACKDROP_HEADER);
}

static uint8_t *BackdropRead(const char *path)
{
    uint32_t size = 0;
    uint8_t *entry = CtrData_Load(path, &size);

    if (!entry)
        return NULL;
    if (size != CTR_BACKDROP_HEADER + CTR_BACKDROP_W * CTR_BACKDROP_H * 2u || memcmp(entry, "G4H1", 4)
        || (entry[4] | entry[5] << 8) != CTR_BACKDROP_W || (entry[6] | entry[7] << 8) != CTR_BACKDROP_H)
    {
        CtrLog_Write(CTR_LOG_GAME, "GEN4 %s: wrong size or kind", path);
        free(entry);
        return NULL;
    }
    return entry;
}

/* The painting's file number for this terrain here and now (environment * 2, + 1 by night), or -1 for none. */
static int HdScene(unsigned terrain)
{
    unsigned map, low = 0, high, env;
    const uint8_t *row;

    if (terrain == BG_TERRAIN_LINK)
        return -1;
    if (!sHd.tried)
    {
        uint32_t size = 0;
        uint8_t *table = CtrData_Load("graphics/gen4/hd/map.bin", &size);

        sHd.tried = true;
        if (table && size >= 6 && !memcmp(table, "G4M1", 4)
            && size == 6u + HD_MAP_ENTRY * (unsigned)(table[4] | table[5] << 8))
        {
            sHd.count = (unsigned)(table[4] | table[5] << 8);
            sHd.table = table;
        }
        else
            free(table);
    }
    if (!sHd.table)
        return -1;
    map = CtrBattleBg_Map();
    high = sHd.count;
    while (low < high)
    {
        unsigned mid = (low + high) / 2;

        row = sHd.table + 6 + mid * HD_MAP_ENTRY;
        if ((unsigned)(row[0] | row[1] << 8) < map)
            low = mid + 1;
        else
            high = mid;
    }
    if (low >= sHd.count)
        return -1;
    row = sHd.table + 6 + low * HD_MAP_ENTRY;
    if ((unsigned)(row[0] | row[1] << 8) != map)
        return -1;
    env = terrain == BG_TERRAIN_UNDERWATER || terrain == BG_TERRAIN_WATER || terrain == BG_TERRAIN_POND ? row[3] : row[2];
    if (env == HD_NONE)
        return -1;
    return (int)(env * 2 + (CtrBattleBg_IsNight() ? 1 : 0));
}

static uint8_t *BgRead(const char *path)
{
    uint32_t size = 0;
    uint8_t *entry = CtrData_Load(path, &size);

    if (!entry)
        return NULL;
    unsigned tiles = size >= BG_HEADER ? entry[4] | entry[5] << 8 : 0;
    if (size < BG_HEADER || memcmp(entry, "G4G1", 4) || !tiles || tiles > BG_TILES_MAX
        || size != BG_HEADER + tiles * 32 + BG_MAP_BYTES)
    {
        CtrLog_Write(CTR_LOG_GAME, "GEN4 %s: wrong size or kind", path);
        free(entry);
        return NULL;
    }
    sBg.tiles = tiles;
    return entry;
}

static const uint8_t *BgEntry(unsigned terrain)
{
    char path[40];
    int hd;
    unsigned key;

    if (terrain >= BG_TERRAINS)
        return NULL;
    hd = HdScene(terrain);
    key = terrain | (unsigned)(hd + 1) << 8;
    if (sBg.tried && sBg.key == key)
        return sBg.entry;
    free(sBg.entry);
    sBg.entry = NULL;
    sBg.tried = true;
    sBg.key = key;
    sBackdrop.active = false;
    if (hd >= 0)
    {
        /* The painting at the screen's own size, if the pack has it (a night one missing, the day one): BG3 then shows
         * nothing of its own, a tile that is empty and a map of it. */
        uint8_t *picture;

        snprintf(path, sizeof(path), "graphics/gen4/hdn/%03d.bin", hd);
        picture = BackdropRead(path);
        if (!picture && (hd & 1))
        {
            snprintf(path, sizeof(path), "graphics/gen4/hdn/%03d.bin", hd - 1);
            picture = BackdropRead(path);
        }
        if (picture)
        {
            uint8_t *empty = calloc(1, BG_HEADER + 32 + BG_MAP_BYTES);

            if (empty)
            {
                memcpy(empty, "G4G1", 4);
                empty[4] = 1;
                free(sBackdrop.data);
                sBackdrop.data = picture;
                sBackdrop.active = true;
                ++sBackdrop.generation;
                sBg.tiles = 1;
                sBg.entry = empty;
                return sBg.entry;
            }
            free(picture);
        }
        snprintf(path, sizeof(path), "graphics/gen4/hd/%03d.bin", hd);
        sBg.entry = BgRead(path);
        if (!sBg.entry && (hd & 1))     /* a place with no night painting keeps its day one */
        {
            snprintf(path, sizeof(path), "graphics/gen4/hd/%03d.bin", hd - 1);
            sBg.entry = BgRead(path);
        }
    }
    if (!sBg.entry)
    {
        snprintf(path, sizeof(path), "graphics/gen4/bg/%03u.bin", terrain);
        sBg.entry = BgRead(path);
    }
    return sBg.entry;
}

/* The evolution scene loads FireRed's plain background (its moving light shows over it): while it does, no scene of the pack stands in,
 * and the next battle loads its own again. */
static bool sNoScenery;

void CtrBattleBg_NoScenery(int on)
{
    sNoScenery = on != 0;
    if (on)
    {
        sBackdrop.active = false;
        sBg.tried = false;
    }
}

int CtrBattleBg_Load(unsigned terrain, unsigned part, void *dest)
{
    const uint8_t *entry = sNoScenery ? NULL : BgEntry(terrain);
    if (!entry)
        return 0;
    switch (part)
    {
    case 0:
        memset(dest, 0, BG_CHAR_BYTES);
        memcpy(dest, entry + BG_HEADER, sBg.tiles * 32);
        return 1;
    case 1:
        memcpy(dest, entry + BG_HEADER + sBg.tiles * 32, BG_MAP_BYTES);
        return 1;
    case 2:
        for (unsigned bank = 0; bank < 3; ++bank)
            memcpy((uint8_t *)dest + bank * 32, entry + 8, 32);
        return 1;
    case 3:
        return 1;
    }
    return 0;
}

/* The field's people (CtrNpc_Match): each person's entry read once and kept while it is on screen, in one of as many
 * slots as the compositor has pictures; the least recently shown goes when a new one comes. A person has nine 32x32
 * frames, the player as many as FireRed's pic table (up to 20), the Fly bird carrying them two 64x64 ones. Each slot
 * has its palette bank; the reflections in water take the banks past them (NPC_REFLECTION_BANK on). */
#define NPC_FRAMES_MAX 32
#define NPC_HEADER 40
#define NPC_REFLECTION_BANK CTR_GEN4_SLOTS
#define NPC_REFLECTION_BANKS (16 - CTR_GEN4_SLOTS)

typedef struct {
    bool used;
    unsigned gfx;
    uint32_t stamp;
    uint8_t *entry;
} Npc;

static Npc sNpcs[CTR_GEN4_SLOTS];
static uint32_t sNpcTick;
static uint32_t sNpcFailed[CTR_NPC_IDS / 32];   /* graphics ids whose entry is not there or not right: asked once */

/* The shiny colours of a follower over its entry's own (3ds_battle_gen4.h, CTR_NPC_FOLLOWER_SHINY). Read when a shiny one comes on the
 * screen, which is rare: nothing is kept. */
static void FollowerShiny(uint8_t *entry, unsigned dex, bool female)
{
    uint32_t size = 0;
    uint8_t *table = CtrData_Load("graphics/gen4/follower/shiny.bin", &size);
    const uint8_t *row;

    if (!table)
        return;
    row = table + 8 + (dex * 2 + (female ? 1 : 0)) * 32;
    if (size == 8 + (CTR_FOLLOWER_SPECIES + 1) * 2 * 32 && !memcmp(table, "G4S1", 4) && dex <= CTR_FOLLOWER_SPECIES)
        for (unsigned i = 0; i < 32; ++i)
            if (row[i])
            {
                memcpy(entry + 8, row, 32);
                break;
            }
    free(table);
}

static Npc *NpcLoad(unsigned gfx)
{
    unsigned i, slot = 0, dex = 0;
    bool female = false, shiny = false;
    char path[64];
    uint32_t size = 0;
    uint8_t *entry;

    LooksFlush();
    for (i = 0; i < CTR_GEN4_SLOTS; ++i)
        if (sNpcs[i].used && sNpcs[i].gfx == gfx)
            return &sNpcs[i];
    if (gfx >= CTR_NPC_IDS || (gfx > 255 && gfx < CTR_NPC_FOLLOWER)
        || (sNpcFailed[gfx / 32] >> (gfx % 32) & 1))
        return NULL;
    sNpcFailed[gfx / 32] |= 1u << (gfx % 32);
    if (gfx >= CTR_NPC_FOLLOWER)
    {
        shiny = gfx - CTR_NPC_FOLLOWER >= CTR_NPC_FOLLOWER_SHINY;
        dex = (gfx - CTR_NPC_FOLLOWER) % CTR_NPC_FOLLOWER_SHINY;
        female = dex >= CTR_NPC_FOLLOWER_FEMALE;
        dex %= CTR_NPC_FOLLOWER_FEMALE;
        snprintf(path, sizeof(path), "graphics/gen4/follower/%03u%s.bin", dex, female ? "_f" : "");
    }
    else if (!LookNpcPath(gfx, path, sizeof(path)))
    {
        if (gfx == CTR_NPC_SURFBLOB)
            return NULL;            /* no Pokemon chosen to surf on (or not in the pack): FireRed's own blob */
        snprintf(path, sizeof(path), "graphics/gen4/npc/%03u.bin", gfx);
    }
    entry = CtrData_Load(path, &size);
    if (!entry)
        return NULL;
    if (size < NPC_HEADER || memcmp(entry, "G4N1", 4) || !entry[4] || entry[4] > NPC_FRAMES_MAX
        || (entry[5] != 32 && entry[5] != 64) || size != NPC_HEADER + entry[4] * (uint32_t)entry[5] * entry[5] / 2)
    {
        CtrLog_Write(CTR_LOG_GAME, "GEN4 %s: wrong size or kind", path);
        free(entry);
        return NULL;
    }
    if (shiny)
        FollowerShiny(entry, dex, female);
    for (i = 0; i < CTR_GEN4_SLOTS; ++i)
        if (!sNpcs[i].used)
        {
            slot = i;
            break;
        }
        else if (sNpcs[i].stamp < sNpcs[slot].stamp)
            slot = i;
    free(sNpcs[slot].entry);
    sNpcs[slot] = (Npc){true, gfx, ++sNpcTick, entry};
    sNpcFailed[gfx / 32] &= ~(1u << (gfx % 32));
    {
        uint16_t palette[16];

        for (i = 0; i < 16; ++i)
            palette[i] = (uint16_t)(entry[8 + i * 2] | entry[9 + i * 2] << 8);
        CtrVideo_SetNpcPalette(slot, palette);
    }
    return &sNpcs[slot];
}

static void NpcDropAll(void)
{
    for (unsigned i = 0; i < CTR_GEN4_SLOTS; ++i)
    {
        free(sNpcs[i].entry);
        sNpcs[i] = (Npc){0};
    }
    memset(sNpcFailed, 0, sizeof(sNpcFailed));
}

/* A follower is in the pack when its entry is: a lookup of the pack's index, remembered (two bits a species). */
bool CtrFollower_Has(unsigned dex, bool female)
{
    static uint8_t known[(CTR_FOLLOWER_SPECIES + 1) * 2 / 4 + 1];     /* 2 bits: asked, there */
    unsigned bit = (dex * 2 + (female ? 1 : 0)) * 2;
    char path[40];
    uint32_t size;

    if (dex < 1 || dex > CTR_FOLLOWER_SPECIES || CtrData_GetBackend() == CTR_DATA_NONE)
        return false;     /* no pack open yet: not an answer to remember */
    if (!(known[bit / 8] >> (bit % 8) & 1))
    {
        snprintf(path, sizeof(path), "graphics/gen4/follower/%03u%s.bin", dex, female ? "_f" : "");
        known[bit / 8] |= (uint8_t)(1u << (bit % 8));
        if (CtrData_Size(path, &size) && size > 40)
            known[bit / 8] |= (uint8_t)(2u << (bit % 8));
    }
    return known[bit / 8] >> (bit % 8) & 2;
}

/* A reflection's colours: FireRed makes its reflection palette from the object's own colour by colour, so each channel
 * of the picture's colours goes the way the object's went, along the straight line that fits its 15 pairs best. */
static unsigned ReflectionBank(const Npc *npc, unsigned slot, const uint16_t *own, const uint16_t *reflected)
{
    static struct { unsigned slot; uint32_t stamp; } banks[NPC_REFLECTION_BANKS];
    static uint32_t tick;
    unsigned bank = 0;
    uint16_t colours[16] = {0};

    for (unsigned i = 0; i < NPC_REFLECTION_BANKS; ++i)
        if (banks[i].stamp && banks[i].slot == slot)
        {
            bank = i;
            break;
        }
        else if (banks[i].stamp < banks[bank].stamp)
            bank = i;
    banks[bank].slot = slot;
    banks[bank].stamp = ++tick;
    for (unsigned shift = 0; shift < 15; shift += 5)
    {
        float sx = 0, sy = 0, sxx = 0, sxy = 0, a = 1, b;

        for (unsigned i = 1; i < 16; ++i)
        {
            float x = (float)(own[i] >> shift & 31), y = (float)(reflected[i] >> shift & 31);

            sx += x;
            sy += y;
            sxx += x * x;
            sxy += x * y;
        }
        if (15 * sxx - sx * sx > 0.5f)
            a = (15 * sxy - sx * sy) / (15 * sxx - sx * sx);
        b = (sy - a * sx) / 15;
        for (unsigned i = 1; i < 16; ++i)
        {
            unsigned c = npc->entry[8 + i * 2] | npc->entry[9 + i * 2] << 8;
            float v = a * (float)(c >> shift & 31) + b + 0.5f;

            colours[i] |= (uint16_t)((v < 0 ? 0u : v > 31 ? 31u : (unsigned)v) << shift);
        }
    }
    CtrVideo_SetNpcPalette(NPC_REFLECTION_BANK + bank, colours);
    return NPC_REFLECTION_BANK + bank;
}

bool CtrNpc_Match(unsigned attr0, unsigned attr1, unsigned attr2, unsigned width, unsigned height, CtrGen4Obj *out)
{
    unsigned gfx = 0, frame = 0, side;
    const uint16_t *unfaded = NULL;
    Npc *npc;
    int shows = CtrNpc_Sprite(attr2 & 1023, attr2 >> 12, attr1 & 511, attr0 & 255, &gfx, &frame, &unfaded);
    bool silhouette = (shows & CTR_NPC_SILHOUETTE) != 0;

    shows &= ~CTR_NPC_SILHOUETTE;
    if (!shows)
        return false;
    npc = NpcLoad(gfx);
    if (!npc)
        return false;
    npc->stamp = ++sNpcTick;
    if (gfx >= CTR_NPC_FOLLOWER && npc->entry[4] == 9 && frame >= 9)
    {
        /* A follower has a person's nine pictures, and the player as the Pokemon runs: the running images of the
         * player's sheet (9-17: south, north and west, three each) are the walking ones. */
        static const uint8_t kRun[9] = {0, 3, 4, 1, 5, 6, 2, 7, 8};

        frame = frame < 18 ? kRun[frame - 9] : 0;
    }
    if (frame >= npc->entry[4])
        frame = 0;                  /* a person's tenth image (a bow) is not drawn */
    (void)width;
    side = npc->entry[5] / 8u;
    out->slot = (unsigned)(npc - sNpcs);
    out->bank = out->slot;
    if (shows >= 2 && unfaded)      /* a reflection: the object's own palette slot, then the reflection's */
        out->bank = ReflectionBank(npc, out->slot, unfaded + 256 + (unsigned)(shows - 2) % 16 * 16,
                                   unfaded + 256 + (attr2 >> 12) * 16);
    out->tiles = npc->entry + NPC_HEADER + frame * side * side * 32;
    /* Each frame has its own tiles in the slot: the compositor checks a cached tile once a screen frame, so two object
     * events with this picture (three Bird Keepers on Route 18) that showed different frames at one address were both
     * drawn with the first one's: a walker without steps, a person looking where another one looks. */
    out->first = frame * side * side;
    if (out->first + side * side > CTR_GEN4_SLOT_TILES)
        out->first = 0;             /* cannot happen with the sizes NpcLoad accepts; then as before, one frame a slot */
    out->side = side;
    out->pivotX = (float)side * 4.0f;
    out->pivotY = (float)side * 8.0f - (float)height / 2.0f;
    out->scale = 1.0f;
    out->unfaded = unfaded;
    out->silhouette = silhouette ? 1 : 0;
    return true;
}

/* The player's whole pictures (CtrPlayer_Swap): FireRed's data for each, as the game gives it (CtrPlayer_Asset), with
 * the pack's entry that takes its place; read once, the first time the BIOS asks with the pack open. */
#define SWAPS (CTR_PLAYER_PICTURES * 2 * 2)

static struct {
    const void *src;
    uint8_t *data;
    uint32_t size;
} sSwaps[SWAPS];
static unsigned sSwapCount;
static bool sSwapsRead;

static void SwapsRead(void)
{
    static const char *const kNames[CTR_PLAYER_PICTURES] = {"front", "intro", "icon"};
    static const char *const kGender[2] = {"boy", "girl"};
    static const char *const kKind[CTR_PLAYER_PICTURES][2] = {{"4bpp", "gbapal"}, {"8bpp", "gbapal"},
                                                               {"4bpp", "gbapal"}};

    sSwapsRead = true;
    for (unsigned which = 0; which < CTR_PLAYER_PICTURES; ++which)
        for (unsigned female = 0; female < 2; ++female)
            for (unsigned palette = 0; palette < 2; ++palette)
            {
                const void *src = CtrPlayer_Asset(which, female, palette);
                char path[64];
                uint32_t size = 0;
                uint8_t *data;

                if (!src)
                    continue;
                {
                    char name[24];

                    snprintf(name, sizeof(name), "%s.%s", kNames[which], kKind[which][palette]);
                    if (!LookPath(female ? LOOK_LEAF : LOOK_RED, name, path, sizeof(path)))
                        snprintf(path, sizeof(path), "graphics/gen4/player/%s_%s.%s", kNames[which], kGender[female],
                                 kKind[which][palette]);
                }
                data = CtrData_Load(path, &size);
                if (!data)
                    continue;
                sSwaps[sSwapCount].src = src;
                sSwaps[sSwapCount].data = data;
                sSwaps[sSwapCount].size = size;
                ++sSwapCount;
            }
}

static void SwapsDropAll(void)
{
    for (unsigned i = 0; i < sSwapCount; ++i)
        free(sSwaps[i].data);
    sSwapCount = 0;
    sSwapsRead = false;
}

bool CtrPlayer_Swap(const void *src, void *dest, uint32_t size)
{
    LooksFlush();
    if (!sSwapsRead)
    {
        if (CtrData_GetBackend() == CTR_DATA_NONE)
            return false;           /* before the pack is open (the BIOS copies from the start) */
        SwapsRead();
    }
    for (unsigned i = 0; i < sSwapCount; ++i)
        if (sSwaps[i].src == src)
        {
            if (sSwaps[i].size != size)
            {
                CtrLog_Write(CTR_LOG_GAME, "GEN4 player picture %u: %lu bytes, FireRed's has %lu", i,
                             (unsigned long)sSwaps[i].size, (unsigned long)size);
                return false;
            }
            memcpy(dest, sSwaps[i].data, size);
            return true;
        }
    return false;
}
