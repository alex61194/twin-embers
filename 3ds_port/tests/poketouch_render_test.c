/* Real renderer with synthetic pack/game bridges; no ROM-derived fixtures. */
#define _POSIX_C_SOURCE 199309L
#include <time.h>
#include <assert.h>
#ifndef PT_SOURCE
#define PT_SOURCE "3ds_poketouch.c"
#endif
#include PT_SOURCE
#include "3ds_text_case_views.h"   /* the game names in proper case, as 3ds_bottom.c gives them */
#include "3ds_pak.h"
#ifdef PT_WITH_OPTIONS
#include "3ds_poketouch_options.h"
#include "3ds_looks.h"
#include "3ds_jukebox.h"
#include "3ds_slots_screen.h"
/* A stub game bridge for the real OPTIONS rows (a viewing aid, with -DPT_WITH_OPTIONS): the defaults, and three looks. */
int CtrPokeTouch_OptionCount(int option) { static const int c[PT_OPT_GAME_COUNT] = {3, 2, 2, 2, 3, 10, 2}; return option >= 0 && option < PT_OPT_GAME_COUNT ? c[option] : 0; }
static int sOptStub[PT_OPT_GAME_COUNT];
int CtrPokeTouch_OptionGet(int option) { return option >= 0 && option < PT_OPT_GAME_COUNT ? sOptStub[option] : 0; }
void CtrPokeTouch_OptionSet(int option, int value) { if (option >= 0 && option < PT_OPT_GAME_COUNT) sOptStub[option] = value; }
void CtrJukebox_Play(int song) { (void)song; }
void CtrJukebox_Restore(void) {}
void CtrJukebox_Cry(int national) { (void)national; }
static int sSurfChoiceStub = -1;
int CtrSurf_Count(void) { return 0; }
const char *CtrSurf_Id(int i) { (void)i; return NULL; }
const char *CtrSurf_Name(int i) { (void)i; return NULL; }
int CtrSurf_Chosen(void) { return sSurfChoiceStub; }
void CtrSurf_Choose(int index) { sSurfChoiceStub = index; }
const char *CtrSurf_Credit(int i) { (void)i; return NULL; }
int CtrSurf_Picture(int i, uint8_t tiles[CTR_LOOK_WALK_BYTES], uint16_t palette[16]) { (void)i; (void)tiles; (void)palette; return 0; }
static int sLookChoiceStub[3] = {-1, -1, -1};
int CtrLooks_Count(void) { return 3; }
const char *CtrLooks_Id(int i) { static const char *const k[3] = {"ash", "gary_kanto", "green"}; return i >= 0 && i < 3 ? k[i] : NULL; }
const char *CtrLooks_Name(int i) { static const char *const k[3] = {"ASH", "GARY", "GREEN"}; return i >= 0 && i < 3 ? k[i] : NULL; }
int CtrLooks_Chosen(int slot) { return sLookChoiceStub[slot]; }
void CtrLooks_Choose(int slot, int index) { sLookChoiceStub[slot] = index; }
const char *CtrLooks_Credit(int i) { static const char *const k[3] = {"By Kalarie", "By Alan_Flygon", "By Poltergeist"}; return i >= 0 && i < 3 ? k[i] : NULL; }
int CtrLooks_Walk(int i, uint8_t tiles[CTR_LOOK_WALK_BYTES], uint16_t palette[16]) { memset(tiles, 0x11 * (i + 1), CTR_LOOK_WALK_BYTES); for (int c = 0; c < 16; ++c) palette[c] = (uint16_t)c; return 1; }
#endif

static uint8_t fixtureTiles[512], fixtureColors[32];
static int fixtureSize = 288, fixtureFail;
static uint8_t font[256 * 64];
static FILE *realPack;
static CtrPakHeader realHeader;
static CtrPakEntry *realIndex;
const uint8_t *CtrTwinFontData(void) { return font; }
static uint8_t fontWidths[256];   /* the game font's widths with PT_PREVIEW_WIDTHS (a viewing aid); else a fixed 5 */
unsigned CtrTwinFontWidth(unsigned code) { return code < 256 && fontWidths[code] ? fontWidths[code] : 5; }
const uint8_t *CtrTwinJapaneseGlyph(unsigned code, uint8_t out[64]) { (void)code; memset(out, 0, 64); return out; }
unsigned CtrTwinJapaneseFontWidth(unsigned code) { (void)code; return 8; }
static uint8_t smallFont[256 * 32];
static uint8_t smallWidths[256];   /* the game's small font and its widths with PT_PREVIEW_SMALLFONT / PT_PREVIEW_SMALLWIDTHS (a viewing aid); else blank glyphs 5 wide */
const uint8_t *CtrTwinSmallFontData(void) { return smallFont; }
unsigned CtrTwinSmallFontWidth(unsigned code) { return code < 256 && smallWidths[code] ? smallWidths[code] : 5; }

/* Literal-only GBA LZ stream, freshly synthesized from the fixture bytes. */
void *CtrData_Load(const char *path, uint32_t *len)
{
    if (realPack) {
        const CtrPakEntry *entry=CtrPak_Find(realIndex,realHeader.entryCount,path);
        assert(entry && !entry->flags && entry->storedSize==entry->rawSize);
        uint8_t *out=malloc(entry->rawSize); assert(out);
        assert(!fseek(realPack,(long)entry->offset,SEEK_SET));
        assert(fread(out,1,entry->rawSize,realPack)==entry->rawSize);
        assert(CtrPak_Crc32(0,out,entry->rawSize)==entry->crc32);
        *len=entry->rawSize; return out;
    }
    if (fixtureFail) return NULL;
    int palette = strstr(path, "icon_palettes/") != NULL;
    const uint8_t *src = palette ? fixtureColors : fixtureTiles;
    unsigned size = palette ? 32u : (unsigned)fixtureSize;
    *len = 4 + size + (size + 7) / 8;
    uint8_t *out = malloc(*len); assert(out);
    out[0] = 0x10; out[1] = size; out[2] = size >> 8; out[3] = 0;
    unsigned pos = 4;
    for (unsigned i = 0; i < size; ++i) {
        if (!(i % 8)) out[pos++] = 0;
        out[pos++] = src[i];
    }
    assert(pos == *len);
    return out;
}
int CtrPokeTouch_DexMonPic(unsigned species, unsigned char *tiles, unsigned short *palette)
{ (void)species; (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_DexMonPic80(unsigned species, unsigned char *pixels, unsigned short *palette)
{ (void)species; (void)pixels; (void)palette; return 0; }
int CtrPokeTouch_DexMenuIcon(int id, unsigned char *tiles, unsigned short *palette)
{ (void)id; (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_DexFootprint(unsigned species, unsigned char *bits)
{ (void)species; (void)bits; return 0; }
int CtrPokeTouch_DexCaughtMarker(unsigned char *tiles, unsigned short *palette)
{ (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_CardTrainerPic(unsigned char *tiles, unsigned short *palette)
{ (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_CardBadges(unsigned char *tiles, unsigned short *palette)
{ (void)tiles; (void)palette; return 0; }
int CtrPokeTouch_MonIcon(unsigned species, unsigned personality, int egg, unsigned char *tiles, unsigned short *palette)
{
    (void)species; (void)personality; (void)egg; (void)tiles; (void)palette;
    return 0;
}
void CtrPokeTouch_MonIconShiny(unsigned species, unsigned personality, unsigned short *palette)
{ (void)species; (void)personality; (void)palette; }
int CtrPokeTouch_ItemIcon(unsigned item, unsigned char *tiles, unsigned short *palette)
{
    memset(tiles, 0x11, 288); memset(palette, 0, 32);
    palette[1] = item == 1 ? 31 : 31 << 10;
    return item != 0;
}
/* The map's art: a flat colour, or (richArt) a small synthetic Kanto: sea, a land of greens in three heights with a road across it, a pale path
 * and some towns (orbs), drawn in the colours the HOME map tells apart (each tile is one colour: tile n has palette entry n). */
static int richArt;
int CtrPokeTouch_MapArt(int group, uint16_t *map, uint8_t *tiles, uint16_t *pal,
                      uint16_t *bgMap, uint8_t *bgTiles)
{
    (void)group;
    memset(map, 0, 30 * 20 * 2); memset(bgMap, 0, 30 * 20 * 2);
    memset(tiles, 0x11, MAP_TILES * 32); memset(bgTiles, 0, MAP_TILES * 32);
    memset(pal, 0, MAP_COLORS * 2); pal[1] = 0x5ab3;
    if (richArt) {
        /* 1 green, 2 road, 3 orb, 4 sea, 5 pale path, 6 the lowest green, 7 a high green */
        static const unsigned short col[] = {0, 1703, 7933, 2303, 27210, 0, 0, 0};
        for (int n = 1; n < 8; ++n) { memset(tiles + n * 32, n * 0x11, 32); pal[n] = col[n]; }
        pal[0] = 32468;
        pal[5] = (unsigned short)(25 | 25 << 5 | 18 << 10);
        pal[6] = (unsigned short)(3 | 16 << 5 | 1 << 10);
        pal[7] = (unsigned short)(21 | 30 << 5 | 7 << 10);
        for (int ty = 2; ty < 18; ++ty)
            for (int tx = 3; tx < 26; ++tx) {
                int t = 1;
                if (tx < 8) t = 6; else if (tx > 19) t = 7;
                if (ty == 8 && tx > 5 && tx < 22) t = 2;
                if (tx == 14 && ty > 4 && ty < 15) t = 2;
                if (ty == 12 && tx > 6 && tx < 14) t = 5;
                if (t == 2 && (tx == 6 || tx == 14 || tx == 21) && ty == 8) t = 3;
                if (tx == 14 && (ty == 5 || ty == 14)) t = 3;
                map[ty * 30 + tx] = (uint16_t)t;
            }
    }
    return 1;
}
/* The map's two icons: none, unless a test asks for synthetic art (a red square for the player, a blue one for the cursor, whose second frame is half of it). */
static int iconArt;
int CtrPokeTouch_MapPlayerIcon(uint8_t *tiles, uint16_t *pal)
{
    if(!iconArt) return 0;
    memset(tiles,0x11,4*32); memset(pal,0,32); pal[1]=0x001f; return 1;
}
int CtrPokeTouch_MapCursorIcon(uint8_t *tiles, uint16_t *pal)
{
    if(!iconArt) return 0;
    memset(tiles,0x22,4*32); memset(tiles+4*32,0x20,4*32); memset(pal,0,32); pal[2]=0x7c00; return 1;
}
int CtrBottomParty_Icon(int slot, unsigned char *tiles, unsigned short *pal)
{ (void)slot; (void)tiles; (void)pal; return 0; }
int CtrBottomParty_ShowcaseIcon(int card, unsigned char *tiles, unsigned short *pal)
{ (void)card; (void)tiles; (void)pal; return 0; }

unsigned CtrBottomSummary_IconSpecies(void) { return 0; }
int CtrBottomSummary_Icon(unsigned char *tiles, unsigned short *pal)
{ (void)tiles; (void)pal; return 0; }
int CtrBottomSummary_Pic(unsigned char *tiles, unsigned short *pal, int *flip)
{ (void)tiles; (void)pal; (void)flip; return 0; }
int CtrBottomSummary_Pic80(unsigned char *pixels, unsigned short *pal, int *flip)
{ (void)pixels; (void)pal; (void)flip; return 0; }
int CtrPokeTouch_Wallpaper(unsigned id, unsigned short *rgb555)
{ (void)id; (void)rgb555; return 0; }
int CtrPokeTouch_MarkShape(int mark, unsigned char *indexes)
{ (void)mark; (void)indexes; return 0; }

static uint16_t canvas[W * H], reference[W * H];
static uint16_t at(int x, int y) { return canvas[x * H + H - 1 - y]; }
/* PT_TIMING=n: each state's incremental Update and full Draw are timed over n runs (microseconds each) and the canvas hashed, so that an
 * optimisation can be shown to cost less and draw the same. */
static int callLine;
static void timing(const CtrPokeTouchView *old, const CtrPokeTouchView *v)
{
    static int shot; const char *e=getenv("PT_TIMING"); int n=e?atoi(e):0;
    static uint16_t keep[W*H]; CtrDirtyList dirty; struct timespec a,b; double up,dr; uint32_t h=2166136261u;
    if(n<=0) return;
    memcpy(keep,canvas,sizeof(keep));
    clock_gettime(CLOCK_MONOTONIC,&a);
    for(int i=0;i<n;++i) { CtrPokeTouchView o=*old; CtrDirty_Clear(&dirty); memcpy(canvas,keep,sizeof(keep)); CtrPokeTouch_Update(canvas,&o,v,&dirty); }
    clock_gettime(CLOCK_MONOTONIC,&b); up=((b.tv_sec-a.tv_sec)*1e9+(b.tv_nsec-a.tv_nsec))/1e3/n;
    clock_gettime(CLOCK_MONOTONIC,&a);
    for(int i=0;i<n;++i) CtrPokeTouch_Draw(canvas,v);
    clock_gettime(CLOCK_MONOTONIC,&b); dr=((b.tv_sec-a.tv_sec)*1e9+(b.tv_nsec-a.tv_nsec))/1e3/n;
    for(int i=0;i<W*H;++i) h=(h^canvas[i])*16777619u;
    fprintf(stderr,"TIMING %03d line %d update %8.1f draw %8.1f hash %08x\n",shot++,callLine,up,dr,h);
    memcpy(canvas,keep,sizeof(keep));
}
/* The Bag is drawn on the floor of HOME's layout, 36 px right and down of where its rectangles are: the tests give its own coordinates. */
static int BagHit36(const CtrPokeTouchView *v,int x,int y) { return CtrPokeTouch_BagHit(v,x+36,y+36); }
static int BagRail36(const CtrPokeTouchBag *b,int y) { return CtrPokeTouch_BagRailTarget(b,y+36); }
/* The native screens are drawn on the floor of HOME's layout, 36 px right and down of where their rectangles are: the tests give the rectangles' own coordinates. */
#define CtrPokeTouch_DexHit(v,x,y) (CtrPokeTouch_DexHit)((v),(x)+(sBallFull?0:36),(y)+(sBallFull?0:36))   /* the Poke Ball Pokedex is in screen pixels */
#define CtrPokeTouch_LearnHit(v,x,y) (CtrPokeTouch_LearnHit)((v),(x)+36,(y)+36)
#define CtrPokeTouch_RelearnHit(v,x,y) (CtrPokeTouch_RelearnHit)((v),(x)+36,(y)+36)
#define CtrPokeTouch_ChoiceHit(v,x,y) (CtrPokeTouch_ChoiceHit)((v),(x)+36,(y)+(sBallFull&&((v)->trade.on||(v)->chat.on)?0:36))   /* the Poke Ball trade and chat sit 36 px right of their rectangles and no lower */
#define CtrPokeTouch_BoxHit(v,x,y) (CtrPokeTouch_BoxHit)((v),(x)+36,(y)+(sBallFull?0:36))   /* so does the Poke Ball PC box */
#define CtrPokeTouch_CardHit(v,x,y) (CtrPokeTouch_CardHit)((v),(x)+(sBallFull?0:36),(y)+(sBallFull?0:36))
static void update_at(int line, CtrPokeTouchView *old, const CtrPokeTouchView *vRaw)
{
    CtrDirtyList dirty; CtrDirty_Clear(&dirty);
    static CtrPokeTouchView vc, oc;
    const CtrPokeTouchView *v = &vc;
    vc = *vRaw; CtrTextCase_Touch(&vc);
    oc = *old; CtrTextCase_Touch(&oc);
    callLine=line; timing(&oc,v);
    CtrPokeTouch_Update(canvas, &oc, v, &dirty);
    memcpy(reference, canvas, sizeof(canvas));
    CtrPokeTouch_Draw(canvas, v);
#ifndef PT_BASELINE
    if (memcmp(reference, canvas, sizeof(canvas))) {
        for(int x=0;x<W;++x) for(int y=0;y<H;++y) {
            unsigned n=x*H+H-1-y;
            if(reference[n]!=canvas[n]) {
                fprintf(stderr,"redraw mismatch line %d (opt sel %u pressed %d zone %u page %u cnt %u options %u) at %d,%d selected=%u pressed=%u save=%u/%u back=%u\n",
                        line,v->optSelected,v->optPressed,v->optZone,v->optPage,v->optCount,v->options,x,y,v->selected,v->pressed,v->save,v->saveState,v->backVisible);
                assert(reference[n]==canvas[n]);
            }
        }
    }
#endif
    *old = *v;
}
#define update(o,v) update_at(__LINE__,o,v)
/* The canvas as a PPM named dir/name.ppm. */
static void ppm(const char *dir, const char *name)
{
    char path[512];
    snprintf(path,sizeof(path),"%s/%s.ppm",dir,name);
    FILE *f=fopen(path,"wb"); assert(f);
    fprintf(f,"P6\n320 240\n255\n");
    for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
        uint16_t c=at(x,y); uint8_t p[3]={(uint8_t)((c>>11)*255/31),(uint8_t)(((c>>5)&63)*255/63),(uint8_t)((c&31)*255/31)};
        fwrite(p,1,3,f);
    }
    fclose(f);
}
#ifndef PT_BASELINE
/* The Llama pieces' test: how many pixels of (x, y, w, h) are not the marker colour; a pixel outside it grown by `grow` that is not is a failure. */
static unsigned llChanged(int x,int y,int w,int h,int grow,const char *name)
{
    unsigned inside=0;
    for(int cy=0;cy<H;++cy) for(int cx=0;cx<W;++cx) {
        int in=cx>=x&&cx<x+w&&cy>=y&&cy<y+h, near=cx>=x-grow&&cx<x+w+grow&&cy>=y-grow&&cy<y+h+grow;
        if(canvas[cx*H+H-1-cy]==0x1357) continue;
        if(!near) { fprintf(stderr,"%s painted outside its rectangle, at %d,%d\n",name,cx,cy); assert(0); }
        if(in) ++inside;
    }
    return inside;
}
#endif
static void decoder(void)
{
#ifndef PT_BASELINE
    uint8_t out[512], pixels[144], saved[144]; uint16_t pal[16];
    const uint8_t literals[] = {0x10,3,0,0,0,1,2,3};
    assert(PokeTouch_Lz77(literals,sizeof(literals),out,3)==3);
    for (unsigned n=0;n<sizeof(literals);++n) assert(!PokeTouch_Lz77(literals,n,out,3));
    assert(!PokeTouch_Lz77(literals,sizeof(literals),out,2));
    const uint8_t repeated[] = {0x10,6,0,0,0x10,1,2,3,0,2};
    assert(PokeTouch_Lz77(repeated,sizeof(repeated),out,6)==6);
    assert(!memcmp(out,"\1\2\3\1\2\3",6));
    const uint8_t invalid[] = {0x10,3,0,0,0x80,0,0};
    assert(!PokeTouch_Lz77(invalid,sizeof(invalid),out,512));
    const uint8_t overrun[] = {0x10,2,0,0,0x40,1,0,0};
    assert(!PokeTouch_Lz77(overrun,sizeof(overrun),out,512));
    assert(!strcmp(sMenuItemArt[3],"card_key"));
    assert(!strcmp(sMenuItemArt[5],"teachy_tv"));
    for (int pitch=3;pitch<=4;++pitch) {
        fixtureSize=pitch==3?288:512;
        memset(fixtureTiles,0,sizeof(fixtureTiles));
        memset(fixtureColors,0,sizeof(fixtureColors));
        fixtureColors[2]=0xff; fixtureColors[3]=0x7f; /* index 1 white */
        /* Odd x/y, across both tile boundaries: upper-left sampling loses it. */
        fixtureTiles[(9/8*pitch+9/8)*32+9%8*4+9%8/2]=0x10;
        assert(CtrPokeTouch_PackMenuIcon(0,pixels,pal));
        assert(pixels[4*12+4]==1 && pixels[0]==0 && pal[0]==0 && pal[1]==0xffff);
        /* Opaque black must remain an opaque index. */
        fixtureColors[2]=fixtureColors[3]=0;
        assert(CtrPokeTouch_PackMenuIcon(0,pixels,pal) && pal[1]==0);
        memcpy(saved,pixels,sizeof(saved)); fixtureFail=1;
        assert(!CtrPokeTouch_PackMenuIcon(0,pixels,pal));
        assert(!memcmp(saved,pixels,sizeof(saved))); fixtureFail=0;
    }
    {
        /* The side menu's soft icons: the pack's 24x24 reduced by area to 16x16, colour over the drawn pixels only. */
        static PtSoft soft;

        fixtureSize=288; memset(fixtureColors,0,sizeof(fixtureColors)); fixtureColors[2]=0xff; fixtureColors[3]=0x7f;
        memset(fixtureTiles,0x11,288);
        assert(PokeTouch_SoftIcon("fame_checker",&soft) && soft.ok);
        for (int i=0;i<PT_SOFT*PT_SOFT;++i) assert(soft.alpha[i]==255 && soft.rgb[i]==0xffff);
        /* Opaque only left of x=11 in every row: a whole output column (x 0-10.5), then a third of one, then none. */
        memset(fixtureTiles,0,288);
        for (int tr=0;tr<3;++tr) for (int row=0;row<8;++row) {
            memset(&fixtureTiles[(tr*3+0)*32+row*4],0x11,4);
            fixtureTiles[(tr*3+1)*32+row*4+0]=0x11; fixtureTiles[(tr*3+1)*32+row*4+1]=0x01;
        }
        assert(PokeTouch_SoftIcon("fame_checker",&soft));
        assert(soft.alpha[5]==255 && soft.alpha[7]>70 && soft.alpha[7]<100 && soft.alpha[8]==0 && soft.alpha[15]==0);
        assert(soft.rgb[7]==0xffff);                              /* a half-covered pixel keeps the colour, not a darker mix */
        memset(fixtureTiles,0,sizeof(fixtureTiles)); assert(!PokeTouch_SoftIcon("fame_checker",&soft));   /* nothing drawn */
        fixtureFail=1; assert(!PokeTouch_SoftIcon("fame_checker",&soft)); fixtureFail=0;
    }
    {
        /* Ascuas 2's text: a line that does not fit ends in "..." (never a glyph cut in half), and fits; one that fits is untouched; a UTF-8
         * letter is not split. (Every glyph is 5 wide in this test.) */
        char out[64];
        assert(!Em2Fit("HELLO",25,out,sizeof(out)) && !strcmp(out,"HELLO"));
        assert(Em2Fit("HELLO WORLD ABC",40,out,sizeof(out)) && !strcmp(out,"HELLO..."));
        assert(UiTextWidth(out,1)<=40);
        assert(Em2Fit("ABCD EFGH",30,out,sizeof(out)) && !strcmp(out,"ABC..."));          /* no space before the dots */
        assert(Em2Fit("AB\303\201" "CDEFG",30,out,sizeof(out)) && !strcmp(out,"AB\303\201..."));
        assert(Em2Fit("ABCDEFGHIJ",12,out,sizeof(out)) && !strcmp(out,"..."));            /* too narrow for any letter: only the dots */
        assert(Em2Fit("ABCDEFGHIJ",50,out,6) && strlen(out)<6);                           /* a small buffer is respected */
        Em2Join(out,sizeof(out),"ONE","TWO"); assert(!strcmp(out,"ONE TWO"));
        Em2Join(out,sizeof(out),"","TWO"); assert(!strcmp(out,"TWO"));
        Em2Join(out,5,"ONE","TWO"); assert(!strcmp(out,"ONE "));
    }
    fixtureSize=287; assert(!CtrPokeTouch_PackMenuIcon(0,pixels,pal));
    fixtureSize=288; memset(fixtureTiles,0,sizeof(fixtureTiles));
    assert(!CtrPokeTouch_PackMenuIcon(0,pixels,pal));
    assert(!CtrPokeTouch_PackMenuIcon(6,pixels,pal));
#endif
}
int main(int argc, char **argv)
{
    if (getenv("PT_STYLE")) CtrPokeTouch_SetStyle(atoi(getenv("PT_STYLE")));   /* a viewing aid: every state drawn in that style */
    decoder(); fixtureFail=1; /* Exercise original fallbacks for the UI. */
#ifndef PT_BASELINE
    const char *packPath=getenv("FIRERED_TEST_PAK");
    if(packPath) {
        realPack=fopen(packPath,"rb"); assert(realPack);
        uint8_t header[64]; assert(fread(header,1,64,realPack)==64);
        static const uint8_t romHash[20]={0x41,0xcb,0x23,0xd8,0xdc,0xcc,0x8e,0xbd,0x7c,0x64,
            0x9c,0xd8,0xfb,0xb5,0x8e,0xea,0xce,0x6e,0x2f,0xdc};
        assert(CtrPak_ParseHeader(header,0x8f71cf3a,romHash,&realHeader)==CTR_PAK_OK);
        size_t size=realHeader.entryCount*40;
        uint8_t *index=malloc(size); realIndex=calloc(realHeader.entryCount,sizeof(*realIndex));
        assert(index && realIndex && fread(index,1,size,realPack)==size);
        assert(CtrPak_ParseIndex(index,&realHeader,realIndex)==CTR_PAK_OK); free(index);
        for(unsigned i=0;i<6;++i) {
            uint8_t pixels[144]; uint16_t palette[16];
            assert(CtrPokeTouch_PackMenuIcon(i,pixels,palette));
        }
        puts("PASS six production icon decoders with real user-owned pack, header/index/payload CRCs");
    }
#endif
    for (int y=-1;y<=H;++y) for (int x=-1;x<=W;++x) {
        static const CtrPokeTouchRect expected[PT_COUNT] = {
            {250,4,68,21},{250,29,68,21},{250,54,68,21},{250,79,68,21},
            {250,104,68,21},{250,129,68,21},{250,158,32,40},{286,158,32,40},{250,204,68,30}};
        int hit=PT_NONE;
        for(int i=0;i<PT_COUNT;++i) if(UiIn(&expected[i],x,y)) hit=i;
        assert(CtrPokeTouch_HitTest(x,y)==hit);
        int gx=-1,gy=-1;
        int inside=x>=4&&x<244&&y>=4&&y<164;
        assert(CtrPokeTouch_ViewportToGba(x,y,&gx,&gy)==inside);
        if(inside) assert(gx==x-4&&gy==y-4);
    }
    CtrPokeTouchView v={0}; v.selected=v.pressed=PT_NONE;
    v.home=1; v.playerX=v.playerY=v.cursorX=v.cursorY=-1;
    v.registeredItem=1; v.bikeItem=2;
    strcpy(v.playerName,"Trades"); strcpy(v.bar[0],"TEST MAP");
    for(int i=0;i<PT_COUNT;++i) v.enabled[i]=1;
    CtrPokeTouch_Draw(canvas,&v);                       /* HOME with no map built yet: the viewport is empty, nothing else */
    {   /* HOME: the map (a flat synthetic art: its colour is no class, so the image is sea and its stripes) fills the viewport, but for the region's red ribbon at its corner (the Llama mockup's KANTO) and the two zoom buttons */
        int rib=UiTextWidth("Kanto",1)+18;
        int steps=0;
        while(!CtrPokeTouch_MapPrepare(0,0)) assert(++steps<200);
        v.mapReady=1; v.mapZoom=HM_ZOOMS-1; v.mapCX=384; v.mapCY=288; v.mapOpen=1;
        CtrPokeTouch_Draw(canvas,&v);
        for(int x=PT_HOME_X;x<PT_HOME_X+PT_VIEW_W;++x) for(int y=PT_HOME_Y;y<PT_HOME_Y+PT_VIEW_H;++y) {
            int onRibbon=x<PT_HOME_X+rib&&y<PT_HOME_Y+13;
            if(onRibbon || UiIn(&(CtrPokeTouchRect){PT_HOME_X+PT_VIEW_W-26,PT_HOME_Y+PT_VIEW_H/2-22,20,44},x,y)) continue;
            assert(at(x,y)==UI_RGB(164,180,255) || at(x,y)==UI_RGB(156,213,255));
        }
        { uint16_t top=sStyleBall?BL_WHITE:LL_RIB_TOP;   /* the ribbon: red from its top (white in the Poke Ball style), 13 rows */
          assert(at(PT_HOME_X,PT_HOME_Y)==top && at(PT_HOME_X,PT_HOME_Y+13)!=top); }
        v.mapReady=0; v.mapZoom=0; sMap.group=-1; CtrPokeTouch_Draw(canvas,&v);
    }
    if(argc>1) { /* Synthetic render for visual QA, never a ROM screenshot. */
        FILE *f=fopen(argv[1],"wb"); assert(f);
        fprintf(f,"P6\n320 240\n255\n");
        for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
            uint16_t c=at(x,y); uint8_t p[3]={(c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31};
            fwrite(p,1,3,f);
        }
        fclose(f);
    }
    FILE *viewports=argc>2?fopen(argv[2],"wb"):NULL;
    CtrPokeTouchView old=v;
    for(int i=0;i<PT_COUNT;++i) {
        v.pressed=i; update(&old,&v); v.pressed=PT_NONE; v.selected=i; update(&old,&v);
        v.enabled[i]=0; v.selected=PT_NONE; update(&old,&v); v.enabled[i]=1; update(&old,&v);
    }
    v.running=1; update(&old,&v); v.registeredItem=2; v.bikeItem=1; update(&old,&v);
    strcpy(v.playerName,"Alex"); update(&old,&v);
    for(int screen=0;screen<4;++screen) {
        v.home=screen==0; v.viewport=screen==1; v.options=screen==2; v.save=screen==3;
        v.optCount=2; strcpy(v.optLabel[0],"Sound"); strcpy(v.optValue[0],"Mono");
        v.savePressed=PT_SAVE_NONE;
        update(&old,&v);
        if(viewports) for(int x=4;x<244;++x) for(int y=4;y<164;++y) {
            uint16_t c=at(x,y); fwrite(&c,2,1,viewports);
        }
    }
    for(int state=SAVE_CONFIRM;state<=SAVE_ERROR;++state) {
        v.saveState=state; update(&old,&v);
        v.saveSel=1; update(&old,&v); v.savePressed=PT_SAVE_FIRST; update(&old,&v);
        /* The classic buttons (240, 157); in the Poke Ball style (a viewing aid, PT_STYLE) YES is at (277, 93) and NO at (277, 129). */
        assert(CtrPokeTouch_SaveHit(getenv("PT_STYLE")?277:240,getenv("PT_STYLE")?93:157,state)==
               (state==SAVE_WRITING?PT_SAVE_NONE:PT_SAVE_FIRST));
        if(getenv("PT_STYLE")) {
            assert(CtrPokeTouch_SaveHit(277,129,state)==(state==SAVE_CONFIRM?PT_SAVE_SECOND:PT_SAVE_NONE));
            assert(CtrPokeTouch_SaveHit(240,157,state)==PT_SAVE_NONE && CtrPokeTouch_SaveHit(277,170,state)==PT_SAVE_NONE);
        }
        v.savePressed=PT_SAVE_NONE; update(&old,&v);
    }
#ifndef PT_BASELINE
    /* The preview under OPTIONS' look rows: a note card in the rows the page does not use, with the look's walking picture
     * (here a pattern and a palette), its name and its artists; it follows the look chosen, and goes with the row. */
    {
        v.home=0; v.viewport=0; v.options=1; v.save=0; v.optCount=4; v.optSelected=1;
        v.optLook.on=1; v.optLook.has=1;
        v.optPageCount=4; v.optPage=3; strcpy(v.optPageName,"Looks"); v.optSwitch[0]=2; v.optSwitch[1]=1;   /* the PAGE button's dots, the switches */
        strcpy(v.optLook.name,"ASH HGSS"); strcpy(v.optLook.credit,"Made by PKMNTrainerRick");
        for(int i=0;i<512;++i) v.optLook.tiles[i]=(uint8_t)(i*7);
        for(int i=1;i<16;++i) v.optLook.palette[i]=(uint16_t)(i*0x0421);
        update(&old,&v);
        {   /* For a look at the screen: PT_PREVIEW_PPM names the file to write, PT_PREVIEW_WALK a walk.bin to show, with its
             * name and artists in PT_PREVIEW_NAME and PT_PREVIEW_CREDIT. */
            const char *out=getenv("PT_PREVIEW_PPM"), *walk=getenv("PT_PREVIEW_WALK");
            if(out && walk) {
                const char *fp=getenv("PT_PREVIEW_FONT");   /* a 256x64-byte glyph file, a local viewing aid */
                if(fp) { FILE *ff=fopen(fp,"rb"); assert(ff); assert(fread(font,1,sizeof(font),ff)==sizeof(font)); fclose(ff); }
                FILE *w=fopen(walk,"rb"); assert(w);
                uint8_t entry[40+512]; assert(fread(entry,1,sizeof(entry),w)==sizeof(entry)); fclose(w);
                memcpy(v.optLook.tiles,entry+40,512);
                for(int i=0;i<16;++i) v.optLook.palette[i]=(uint16_t)(entry[8+i*2]|entry[9+i*2]<<8);
                snprintf(v.optLook.name,sizeof(v.optLook.name),"%s",getenv("PT_PREVIEW_NAME")?getenv("PT_PREVIEW_NAME"):"LOOK");
                snprintf(v.optLook.credit,sizeof(v.optLook.credit),"%s",getenv("PT_PREVIEW_CREDIT")?getenv("PT_PREVIEW_CREDIT"):"");
                int first=getenv("PT_PREVIEW_ROWS") && atoi(getenv("PT_PREVIEW_ROWS"))==5;   /* the page with REUSABLE TMS: five rows */
                v.optCount=first?5:4; v.optSelected=first?2:1;
                strcpy(v.optLabel[0],"EXP share"); strcpy(v.optValue[0],"Off");
                if(first) { strcpy(v.optLabel[1],"Reusable TMs"); strcpy(v.optValue[1],"Off"); }
                strcpy(v.optLabel[first+1],"Red look"); strcpy(v.optValue[first+1],v.optLook.name);
                strcpy(v.optLabel[first+2],"Leaf look"); strcpy(v.optValue[first+2],"Default");
                strcpy(v.optLabel[first+3],"Rival look"); strcpy(v.optValue[first+3],"Default");
                update(&old,&v);
                FILE *f=fopen(out,"wb"); assert(f);
                fprintf(f,"P6\n320 240\n255\n");
                for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
                    uint16_t c=at(x,y); uint8_t p[3]={(uint8_t)((c>>11)*255/31),(uint8_t)(((c>>5)&63)*255/63),(uint8_t)((c&31)*255/31)};
                    fwrite(p,1,3,f);
                }
                fclose(f);
            }
        }
        strcpy(v.optLook.name,"GARY"); strcpy(v.optLook.credit,"Made by Alan_Flygon, a credit long enough to need a second and a third line of the note card");
        update(&old,&v);
        v.optLook.has=0; strcpy(v.optLook.name,"Default"); update(&old,&v);       /* the default: no picture */
        v.optCount=5; v.optLook.has=1; strcpy(v.optLook.name,"ASH HGSS"); update(&old,&v);   /* five rows: the card is 42 high, the picture at its own size */
        v.optCount=6; update(&old,&v);                                            /* six: no room for the card at all */
        v.optCount=7; update(&old,&v);                                            /* a page of seven rows has no room: no panel */
        v.optCount=4; v.optLook.on=0; update(&old,&v);                           /* another row selected: the panel goes */
        memset(&v.optLook,0,sizeof(v.optLook)); v.optCount=2; v.optSelected=0; v.options=0; v.home=1; update(&old,&v);
    }
#endif
    /* Ascuas 2: the screens the owner's mockup draws, each through the incremental path first (every press, selection and value
     * change must equal a full redraw) and then, with PT_PREVIEW_DIR, written as a PPM (PT_PREVIEW_FONT and PT_PREVIEW_WIDTHS: the
     * game's glyphs and widths, local viewing aids). */
    {
        const char *dir=getenv("PT_PREVIEW_DIR"), *fp=getenv("PT_PREVIEW_FONT"), *wp=getenv("PT_PREVIEW_WIDTHS");
        if(dir && fp) { FILE *ff=fopen(fp,"rb"); assert(ff); assert(fread(font,1,sizeof(font),ff)==sizeof(font)); fclose(ff); memset(sPtFontReady,0,sizeof(sPtFontReady)); }
        if(dir && wp) { FILE *ff=fopen(wp,"rb"); assert(ff); assert(fread(fontWidths,1,sizeof(fontWidths),ff)==sizeof(fontWidths)); fclose(ff); memset(sPtFontReady,0,sizeof(sPtFontReady)); }
        if(dir && getenv("PT_PREVIEW_SMALLFONT")) { FILE *ff=fopen(getenv("PT_PREVIEW_SMALLFONT"),"rb"); assert(ff); assert(fread(smallFont,1,sizeof(smallFont),ff)==sizeof(smallFont)); fclose(ff); }
        if(dir && getenv("PT_PREVIEW_SMALLWIDTHS")) { FILE *ff=fopen(getenv("PT_PREVIEW_SMALLWIDTHS"),"rb"); assert(ff); assert(fread(smallWidths,1,sizeof(smallWidths),ff)==sizeof(smallWidths)); fclose(ff); }
        CtrPokeTouchView s={0}; CtrPokeTouchView before; s.selected=s.pressed=PT_NONE; s.optPressed=-1;
        for(int i=0;i<PT_COUNT;++i) s.enabled[i]=1;
        s.registeredItem=1; s.bikeItem=2; strcpy(s.playerName,"Rick"); s.playerX=s.playerY=-1;
        #define SHOT(name) do { update(&old,&s); if(dir) ppm(dir,name); } while(0)
        /* The PC box and the naming keyboard (Llama, mockup panels 8 and 10): each state through the incremental path. */
        {
            CtrPokeTouchView b2=s; memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE;
            b2.home=0; b2.box.on=1; b2.box.state=PT_BOX_STATE_BOX; b2.box.area=ST_AREA_BOX; b2.box.pos=7; b2.box.pressed=-1; b2.box.message[0]=0xff;
            for(int i=0;i<PT_BOX_SLOTS;i+=3) b2.box.slot[i].species=1+i;
            memset(b2.box.boxName,0xff,sizeof(b2.box.boxName)); memcpy(b2.box.boxName,"»¼½",3);
            update(&old,&b2); if(dir) ppm(dir,"box_cursor");
            { /* A shiny one's star: in its cell of the box, and after its name in the note and in the party. */
              CtrPokeTouchView sh=b2; int gold=0;
              sh.box.slot[9].shiny=1; update(&b2,&sh);
              for(int y=0;y<H;++y) for(int x=0;x<W;++x) gold+=at(x,y)==UI_RGB(255,213,82);
              assert(gold>=23);
              sh.box.mon=sh.box.slot[9]; memset(sh.box.monText,0xff,sizeof(sh.box.monText)); memset(sh.box.monText[0],0xbb,10);
              update(&b2,&sh); if(dir) ppm(dir,"box_shiny");
              CtrPokeTouchView pt=sh; pt.box.area=ST_AREA_PARTY; pt.box.pos=2;
              for(int i=0;i<6;++i) { pt.box.party[i].species=(uint16_t)(1+i); pt.box.party[i].shiny=1; memset(pt.box.partyName[i],0xff,12); memset(pt.box.partyName[i],0xbb,(size_t)(i<2?10:5)); }
              update(&sh,&pt); if(dir) ppm(dir,"box_party_shiny"); update(&pt,&b2); }
            b2.box.pos=8; update(&old,&b2); b2.box.area=ST_AREA_TITLE; update(&old,&b2);
            b2.box.area=ST_AREA_BUTTONS; b2.box.pos=1; update(&old,&b2); b2.box.pos=0; b2.box.pressed=ST_HIT_BUTTON_PARTY; update(&old,&b2); b2.box.pressed=-1;
            { CtrPokeTouchView so=b2; so.box.area=ST_AREA_BOX; so.box.pos=3; so.box.sortOn=1; so.box.sortMode=-1; update(&old,&so); if(dir) ppm(dir,"box_sort_button");
              so.box.sortScreen=1; so.box.sortMode=2; update(&old,&so); if(dir) ppm(dir,"box_sort_screen");
              if(getenv("PT_STYLE") && atoi(getenv("PT_STYLE"))==1) {   /* hit codes in the Poke Ball style (the frame is shifted by the layout) */
                CtrPokeTouchRect dummy; (void)dummy;
                int found[4]={0,0,0,0}, back=0, none=0;
                for(int y=0;y<240;++y) { for(int x=0;x<320;++x) { int h=CtrPokeTouch_BoxHit(&so,x,y); if(h>=ST_HIT_SORT_MODE && h<ST_HIT_SORT_MODE+4) found[h-ST_HIT_SORT_MODE]++; else if(h==ST_HIT_SORT_BACK) back++; else if(h==ST_HIT_NONE) none++; else assert(0); } }
                for(int i=0;i<4;++i) { assert(found[i]>500); }
                assert(back>500 && none>0);
                so.box.sortScreen=0; int sortPix=0;
                for(int y=0;y<240;++y) { for(int x=0;x<320;++x) { if(CtrPokeTouch_BoxHit(&so,x,y)==ST_HIT_BUTTON_SORT) sortPix++; } }
                assert(sortPix>1000); so.box.sortOn=0;
                for(int y=0;y<240;++y) { for(int x=0;x<320;++x) { assert(CtrPokeTouch_BoxHit(&so,x,y)!=ST_HIT_BUTTON_SORT); } }
              }
            }
            b2.box.area=ST_AREA_PARTY; b2.box.pos=2; for(int i=0;i<6;++i) b2.box.party[i].species=1+i; update(&old,&b2); if(dir) ppm(dir,"box_party");
        {
            CtrPokeTouchView b3=s; CtrPokeTouchView o3; memset(&o3,0,sizeof(o3)); o3.selected=o3.pressed=PT_NONE;
            b3.home=0; b3.bag.on=1; b3.bag.pocket=0; b3.bag.state=PT_BAG_STATE_LIST; b3.bag.count=9; b3.bag.cursor=1; b3.bag.pressed=-1;
            for(int i=0;i<PT_BAG_ROWS;++i) { b3.bag.row[i].item=13+i; b3.bag.row[i].qty=(uint16_t)(3+i*20); strcpy(b3.bag.row[i].name,"Potion"); }
            strcpy(b3.bag.selName,"Potion"); b3.bag.selItem=13; strcpy(b3.bag.selDesc,"Restores 20 HP.");
            update(&o3,&b3); if(dir) ppm(dir,"bag_list");
            /* The rail is a slider: the arrows are their buttons, the rail between them is hit anywhere, and its target never goes back. */
            if(!sStyleBall) {
            assert( BagHit36(&b3,230,150)==PT_BAG_HIT_DOWN &&  BagHit36(&b3,230,40)==-1);
            assert( BagHit36(&b3,230,70)==PT_BAG_HIT_RAIL &&  BagHit36(&b3,230,130)==PT_BAG_HIT_RAIL);
            { int last=-1; for(int y=50;y<=145;++y){ int t= BagRail36(&b3.bag,y); assert(t>=last&&t>=0&&t<=b3.bag.count); last=t; }
              assert( BagRail36(&b3.bag,40)==0 &&  BagRail36(&b3.bag,150)==b3.bag.count); }
            } else {
              /* Poke Ball: the Bag on the whole lower screen, its own rectangles (raw lower-screen coordinates). */
              assert(CtrPokeTouch_BagHit(&b3,200,15)==PT_BAG_HIT_ROW && CtrPokeTouch_BagHit(&b3,200,150)==PT_BAG_HIT_ROW+5 && CtrPokeTouch_BagHit(&b3,20,20)==PT_BAG_HIT_TAB);
              assert(CtrPokeTouch_BagHit(&b3,60,20)==PT_BAG_HIT_TAB+1 && CtrPokeTouch_BagHit(&b3,286,192)==PT_BAG_HIT_QTY_CANCEL);
              assert(CtrPokeTouch_BagHit(&b3,310,10)==PT_BAG_HIT_RAIL && CtrPokeTouch_BagHit(&b3,310,160)==PT_BAG_HIT_RAIL && CtrPokeTouch_BagHit(&b3,60,100)==-1);
              assert(CtrPokeTouch_HitTest(10,100)==PT_NONE && CtrPokeTouch_HitBack(286,192) && !CtrPokeTouch_HitBack(10,10) && sBallFull);
              { int last=-1; for(int y=5;y<=166;++y){ int t=CtrPokeTouch_BagRailTarget(&b3.bag,y); assert(t>=last&&t>=0&&t<=b3.bag.count); last=t; }
                assert(CtrPokeTouch_BagRailTarget(&b3.bag,5)==0 && CtrPokeTouch_BagRailTarget(&b3.bag,167)==b3.bag.count); }
            }
            /* A mart's BUY list, the key items with a shortcut, and an item's menu: more states to look at (and to keep drawing without a fault). */
            { const CtrPokeTouchView base=b3; CtrPokeTouchView b4=b3; b4.bag.kind=PT_BAG_KIND_SHOP; strcpy(b4.bag.title,"BUY"); b4.bag.money=12400; b4.bag.use=PT_BAG_USE_FIELD; b4.bag.showOwned=1; b4.bag.owned=3;
              for(int i=0;i<PT_BAG_ROWS;++i) b4.bag.row[i].price=(uint16_t)(300+i*400);
              update(&b3,&b4); if(dir) ppm(dir,"bag_shop");
              b4=base; b4.bag.sortOn=1; b4.bag.sortMode=2; update(&b3,&b4); if(dir) ppm(dir,"bag_sort");
              if(getenv("PT_STYLE") && atoi(getenv("PT_STYLE"))==1) { assert(CtrPokeTouch_BagHit(&b4,20,159)==PT_BAG_HIT_SORT && CtrPokeTouch_BagHit(&b4,57,159)==PT_BAG_HIT_SORT+1 && CtrPokeTouch_BagHit(&b4,94,159)==PT_BAG_HIT_SORT+2);
                b4.bag.sortOn=0; assert(CtrPokeTouch_BagHit(&b4,20,159)==-1); }
              b4=base; b4.bag.pocket=1; b4.bag.regX=b4.bag.row[1].item; b4.bag.cursor=2; update(&b3,&b4); if(dir) ppm(dir,"bag_keys");
              b4=base; b4.bag.state=PT_BAG_STATE_ACTIONS; b4.bag.menuCount=4; b4.bag.menuCursor=1; strcpy(b4.bag.menuName[0],"USE"); strcpy(b4.bag.menuName[1],"GIVE"); strcpy(b4.bag.menuName[2],"TOSS"); strcpy(b4.bag.menuName[3],"CANCEL");
              update(&b3,&b4); if(dir) ppm(dir,"bag_menu");
              { static const struct { int state; const char *name; } more[]={{PT_BAG_STATE_QUANTITY,"bag_quantity"},{PT_BAG_STATE_YESNO,"bag_yesno"},{PT_BAG_STATE_MESSAGE,"bag_message"}};
                for(int k=0;k<3;++k) { b3=b4; b4.bag.state=(uint8_t)more[k].state; b4.bag.menuCursor=0; b4.bag.tossCount=3; strcpy(b4.bag.prompt,"Throw away this item?"); update(&b3,&b4); if(dir) ppm(dir,more[k].name); } }
              b3=base; update(&b4,&b3); }
            old=b3;      /* the canvas holds the Bag now: the next update's old view is the one on the screen */
        }
            b2.box.pos=6; update(&old,&b2); b2.box.area=ST_AREA_BOX; b2.box.pos=3;
            {   /* the box's menu with FireRed's words (the last row, EXIT, is the dark one), the cursor on a middle row and on the last */
                static const char *const w[4]={"Move","Summary","Release","Exit"};
                memset(b2.box.menu,0xff,sizeof(b2.box.menu));
                for(int i=0;i<4;++i) for(int n=0;w[i][n];++n) b2.box.menu[i][n]=(uint8_t)(w[i][n]>='a'?0xD5+(w[i][n]-'a'):0xBB+(w[i][n]-'A'));
                b2.box.state=PT_BOX_STATE_MENU; b2.box.menuCount=4; b2.box.menuCursor=1; update(&old,&b2); if(dir) ppm(dir,"box_menu");
                b2.box.menuCursor=3; update(&old,&b2); if(dir) ppm(dir,"box_menu_exit");
                b2.box.pressed=ST_HIT_MENU_BASE+3; update(&old,&b2); if(dir) ppm(dir,"box_menu_exit_pressed"); b2.box.pressed=-1;
            }
            b2.box.menuCursor=3; update(&old,&b2);
            b2.box.state=PT_BOX_STATE_YESNO; b2.box.menuCursor=1; update(&old,&b2); if(dir) ppm(dir,"box_yesno");
            b2.box.state=PT_BOX_STATE_CHOOSE; b2.box.chooseCount=12; update(&old,&b2); if(dir) ppm(dir,"box_choose");
            b2.box.state=PT_BOX_STATE_MARKS; b2.box.marks=5; b2.box.menuCursor=1; update(&old,&b2); b2.box.menuCursor=5; update(&old,&b2); if(dir) ppm(dir,"box_marks");
            {   /* the box's own words in the note (what pressing CLOSE BOX asks, a message that waits for a tap): readable on the white under the band */
                const char *q="Continue Box operations"; int n=0;
                memset(b2.box.message,0xff,sizeof(b2.box.message));
                for(;q[n];++n) b2.box.message[n]=(uint8_t)(q[n]==' '?0x00:q[n]>='a'?0xD5+(q[n]-'a'):0xBB+(q[n]-'A'));
                b2.box.state=PT_BOX_STATE_MESSAGE; update(&old,&b2); if(dir) ppm(dir,"box_message");
                b2.box.state=PT_BOX_STATE_YESNO; b2.box.menuCursor=0; update(&old,&b2); if(dir) ppm(dir,"box_message_yesno");
                b2.box.message[0]=0xff;
            }
            b2.box.state=PT_BOX_STATE_BOX; b2.box.on=0; b2.name.on=1; b2.name.page=1; b2.name.cols=8; b2.name.maxChars=7; b2.name.len=3; b2.name.curCol=4; b2.name.curRow=1; b2.name.pressed=-1;
            memset(b2.name.key,0xff,sizeof(b2.name.key)); memset(b2.name.text,0xff,sizeof(b2.name.text));
            for(int r=0;r<3;++r) for(int c=0;c<8;++c) b2.name.key[r][c]=(uint8_t)(0xbb+r*8+c);
            b2.name.text[0]=0xbb; b2.name.text[1]=0xc5; b2.name.text[2]=0xbf; memset(b2.name.title,0xff,sizeof(b2.name.title));
            update(&old,&b2); if(dir) ppm(dir,"naming");
            {   /* the Poke Ball keyboard (3ds_ball_naming_impl.h): keys, tabs, DELETE and OK in screen pixels (cols 8: keys 37 wide from x 5, rows 22 apart from y 64) */
                int keep=getenv("PT_STYLE")?atoi(getenv("PT_STYLE")):0;
                CtrPokeTouch_SetStyle(1); memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE; update(&old,&b2); if(dir && !getenv("PT_STYLE")) ppm(dir,"naming_ball");
                assert(CtrPokeTouch_NameHit(&b2,10,70)==PT_NAME_HIT_KEY && CtrPokeTouch_NameHit(&b2,90,70)==PT_NAME_HIT_KEY+2);
                assert(CtrPokeTouch_NameHit(&b2,285,115)==PT_NAME_HIT_KEY+2*PT_NAME_COLS+7 && CtrPokeTouch_NameHit(&b2,130,95)==PT_NAME_HIT_KEY+PT_NAME_COLS+3);
                assert(CtrPokeTouch_NameHit(&b2,42,70)==-1 && CtrPokeTouch_NameHit(&b2,318,70)==-1 && CtrPokeTouch_NameHit(&b2,10,135)==-1);   /* a gap, past the last column, the empty fourth row */
                assert(CtrPokeTouch_NameHit(&b2,30,45)==PT_NAME_HIT_TAB+1 && CtrPokeTouch_NameHit(&b2,100,45)==PT_NAME_HIT_TAB+2 && CtrPokeTouch_NameHit(&b2,160,45)==PT_NAME_HIT_TAB);
                assert(CtrPokeTouch_NameHit(&b2,200,45)==PT_NAME_HIT_DELETE && CtrPokeTouch_NameHit(&b2,290,45)==PT_NAME_HIT_OK && CtrPokeTouch_NameHit(&b2,100,20)==-1);
                {   /* an empty cell ("mnopqrs" leaves the eighth one EOS): FireRed's D-pad stops there, and the cursor must still show */
                    uint16_t gap;
                    b2.name.key[2][7]=0xff; b2.name.curCol=0; b2.name.curRow=0; update(&old,&b2); gap=at(296,118);
                    b2.name.curCol=7; b2.name.curRow=2; update(&old,&b2); assert(at(296,118)!=gap);
                    b2.name.key[2][7]=(uint8_t)(0xbb+2*8+7); b2.name.curCol=4; b2.name.curRow=1;
                }
                CtrPokeTouch_SetStyle(keep); memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE; update(&old,&b2);
            }
            b2.name.curCol=8; b2.name.curRow=0; update(&old,&b2); b2.name.curRow=2; update(&old,&b2); b2.name.pressed=PT_NAME_HIT_KEY; update(&old,&b2);
            b2.name.on=0; update(&old,&b2);
        }
        /* HOME with a destination chosen on the map: the name, the region and the hint. */
        memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE;
        s.home=1; s.mapGroup=0; s.cursorX=10; s.cursorY=8; s.flyOk=1; strcpy(s.bar[0],"VERMILION CITY"); strcpy(s.bar[1],"Fly available"); strcpy(s.bar[2],"Tap again to Fly");
        SHOT("home");
        s.selected=PT_OPTIONS; s.pressed=PT_BAG; SHOT("home_pressed"); s.pressed=PT_NONE; s.selected=PT_NONE; s.running=1; SHOT("home_running"); s.running=0;
        /* OPTIONS, page 2: switches, values, levels; then each press and selection moves. */
        s.home=0; s.options=1; s.optCount=7; s.optPage=1; s.optPageCount=4; strcpy(s.optPageName,"Extras");
        static const char *const labels[7]={"Type matchup","Move details","Day/Night","Hour","Embers","Repel again","Companion"};
        for(int i=0;i<7;++i) strcpy(s.optLabel[i],labels[i]);
        s.optSwitch[0]=2; s.optSwitch[1]=2; strcpy(s.optValue[2],"Clock"); strcpy(s.optValue[3],"12:00");
        s.optSegCount[4]=3; s.optSegValue[4]=2; strcpy(s.optSegName[4][0],"Off"); strcpy(s.optSegName[4][1],"Low"); strcpy(s.optSegName[4][2],"High");
        s.optSwitch[5]=1; s.optSegCount[6]=3; s.optSegValue[6]=2; strcpy(s.optSegName[6][0],"Off"); strcpy(s.optSegName[6][1],"Follow"); strcpy(s.optSegName[6][2],"Be it");
        s.optSelected=6; strcpy(s.bar[0],"Companion"); strcpy(s.bar[1],"A Pokemon follows you,"); strcpy(s.bar[2],"or you are that Pokemon.");
        s.backVisible=1; s.backEnabled=1;
        SHOT("options2");
        /* The keypad of the private room's code over the rows: five digits typed, then a key held, then sixteen (OK lit) and a plain code (OK dead); each a redraw. Every
         * key is where the hit test finds it, and nowhere else. */
        {
            CtrPokeTouchView p=s;
            p.optPad.on=1; p.optPad.len=5; p.optPad.ok=0; p.optPad.pressed=-1; strcpy(p.optPad.code,"48291");
            strcpy(p.bar[0],"Private room"); strcpy(p.bar[1],"NEW makes a code; your friends"); strcpy(p.bar[2],"type the same 16 digits.");
            update(&old,&p); if(dir) ppm(dir,"opt_pad");
            p.optPad.pressed=5; update(&old,&p); if(dir) ppm(dir,"opt_pad_pressed");
            p.optPad.pressed=-1; p.optPad.len=16; p.optPad.ok=1; strcpy(p.optPad.code,"4829137650218394"); update(&old,&p); if(dir) ppm(dir,"opt_pad_full");
            p.optPad.ok=0; strcpy(p.optPad.code,"7878787878787878"); update(&old,&p); if(dir) ppm(dir,"opt_pad_plain");
            p.optPad.pressed=PT_PAD_KEY_NEW; update(&old,&p); if(dir) ppm(dir,"opt_pad_new_pressed"); p.optPad.pressed=-1;
            for(int key=0;key<PT_PAD_KEYS;++key) {
                int found=0;
                for(int y=0;y<240 && !found;++y) for(int x=0;x<320;++x) if(CtrPokeTouch_PadHit(x,y)==key) { found=1; break; }
                assert(found);
            }
            assert(CtrPokeTouch_PadHit(0,0)==-1 && CtrPokeTouch_PadHit(319,239)==-1);
        }
        /* Mystery Gift over the rows: the wait, a list of five (two pages), a press, a message; each a redraw, every button where the hit test finds it. */
        {
            CtrPokeTouchView p=s;
            CtrPokeTouchGift *g=&p.optGift;
            static const char *const titles[4]={"Cinco Poke Balls","Pikachu variocolor","Caramelo raro","Charmander"};
            int seen[32]={0};
            g->on=1; g->pressed=-1; g->state=PT_GIFT_WAIT; strcpy(g->message[0],"Conectando con el servidor...");
            strcpy(p.bar[0],"Regalo misterioso"); p.bar[1][0]=p.bar[2][0]=0;
            update(&old,&p); if(dir) ppm(dir,"gift_wait");
            g->state=PT_GIFT_LIST; g->count=4; g->sel=1; g->pages=2; g->canTake=1; g->taken[2]=1; g->pokemon[1]=g->pokemon[3]=1;
            for(int i=0;i<4;++i) { static const uint16_t v[4]={4,25,68,4}; static const uint8_t n[4]={5,5,1,10}; strcpy(g->title[i],titles[i]); g->value[i]=v[i]; g->amount[i]=n[i]; g->shiny[i]=i==1; }
            strcpy(p.bar[1],"Pok\xC3\xA9mon, Nv. 5, variocolor.");
            update(&old,&p); if(dir) ppm(dir,"gift_list");
            g->pressed=PT_GIFT_HIT_TAKE; update(&old,&p); if(dir) ppm(dir,"gift_list_pressed"); g->pressed=-1;
            g->sel=2; g->canTake=0; update(&old,&p); if(dir) ppm(dir,"gift_list_taken");
            for(int y=0;y<240;++y) for(int x=0;x<320;++x) { int h=CtrPokeTouch_GiftHit(g,x,y); if(h>=0) seen[h]=1; }
            assert(seen[0] && seen[1] && seen[2] && seen[3] && !seen[PT_GIFT_HIT_TAKE] && seen[PT_GIFT_HIT_BACK] && seen[PT_GIFT_HIT_MORE] && !seen[PT_GIFT_HIT_OK]);
            g->state=PT_GIFT_MESSAGE; strcpy(g->message[0],"\xC2\xA1Regalo recibido!"); strcpy(g->message[1],"Se ha unido a tu equipo."); strcpy(g->message[2],"\xC2\xA1Guarda la partida!");
            update(&old,&p); if(dir) ppm(dir,"gift_message");
            g->on=0; update(&old,&p);
            update(&old,&s);
        }
        if(sStyleBall) {
            /* The Jukebox page's two lists: every title shown, both keys and the rail's two ends answer, and the last page of the cries. */
            CtrPokeTouchView p=s;
            CtrPokeTouchJuke *j=&p.optJuke;
            for(int list=0;list<2;++list) for(int at=0;at<3;++at) {
                int count=list?386:92, value=at==0?0:at==1?count/2:count-1, first=CtrPokeTouch_JukeFirst(value,count), row=-1, zone=0, seen[2]={0}, shown=0, low=count, high=-1;
                char name[32];
                assert(first>=0 && first+PT_JUKE_ROWS<=count && value>=first && value<first+PT_JUKE_ROWS);
                j->on=1; j->list=(uint8_t)list; j->value=(int16_t)value; j->count=(int16_t)count; j->mon.species=(uint16_t)(list?25:0);
                for(int i=0;i<PT_JUKE_ROWS;++i) snprintf(j->name[i],sizeof(j->name[i]),list?"%03d Pikachu":"Pueblo Paleta %d",first+i+1);
                strcpy(p.bar[0],"Jukebox"); update(&old,&p); snprintf(name,sizeof(name),"juke_%d%d",list,at); if(dir) ppm(dir,name);
                for(int y=0;y<240;++y) for(int x=0;x<320;++x) if(CtrPokeTouch_JukeHit(list,value,count,x,y,&row,&zone)==1) {
                    if(zone==PT_OPT_ZONE_LABEL) { assert(row==0||row==1); seen[row]=1; continue; }
                    int n=zone-PT_OPT_ZONE_SEG; assert(row==list && n>=0 && n<count);
                    if(x<290) shown|=1<<(n-first); else { if(n<low) low=n; if(n>high) high=n; }
                }
                assert(seen[0]&&seen[1]&&shown==(1<<PT_JUKE_ROWS)-1&&low==0&&high==count-1);
            }
            update(&old,&s);
        }
        {   /* The save slots' screen, drawn before the game: the list, the copies, the question and a message, each key where its hit test says. */
            CtrSlotsScreen sl; int seen[128]={0};
            memset(&sl,0,sizeof(sl));
            sl.slot[0]=(CtrSlotInfo){1,1,1,"Alex",42,17}; sl.slot[1]=(CtrSlotInfo){1,1,1,"Nuzlocke",3,5}; sl.slot[3]=(CtrSlotInfo){1,1,0,"",0,0}; sl.slot[4]=(CtrSlotInfo){1,0,0,"",0,0};
            sl.copy[0]=(CtrSlotInfo){1,1,1,"Alex",41,2}; sl.cursor=1;
            CtrPokeTouch_SlotsDraw(canvas,&sl); if(dir) ppm(dir,"slots_list");
            for(int y=0;y<240;++y) for(int x=0;x<320;++x) { int h=CtrPokeTouch_SlotsHit(&sl,x,y); if(h>=0) seen[h]=1; }
            for(int i=0;i<CTR_SLOT_COUNT;++i) assert(seen[PT_SLOTS_HIT_ROW+i]);
            assert(seen[CTR_SLOTS_KEY_X]&&seen[CTR_SLOTS_KEY_Y]&&!seen[CTR_SLOTS_KEY_B]);
            sl.cursor=0; sl.lastTap=1; sl.mode=CTR_SLOTS_MODE_COPIES; CtrPokeTouch_SlotsDraw(canvas,&sl); if(dir) ppm(dir,"slots_copies");
            assert(CtrPokeTouch_SlotsHit(&sl,286,192)==CTR_SLOTS_KEY_B && CtrPokeTouch_SlotsHit(&sl,100,60)==PT_SLOTS_HIT_ROW);
            sl.mode=CTR_SLOTS_MODE_ASK; CtrPokeTouch_SlotsDraw(canvas,&sl); if(dir) ppm(dir,"slots_ask");
            assert(CtrPokeTouch_SlotsHit(&sl,108,136)==CTR_SLOTS_KEY_A && CtrPokeTouch_SlotsHit(&sl,212,136)==CTR_SLOTS_KEY_B && CtrPokeTouch_SlotsHit(&sl,20,20)==-1);
            sl.mode=CTR_SLOTS_MODE_MESSAGE; strcpy(sl.message[0],"Partida copiada"); strcpy(sl.message[1],"Ahora tambi\xC3\xA9n en la ranura 3."); CtrPokeTouch_SlotsDraw(canvas,&sl); if(dir) ppm(dir,"slots_message");
            assert(CtrPokeTouch_SlotsHit(&sl,20,20)==CTR_SLOTS_KEY_A);
            CtrPokeTouch_Draw(canvas,&s); old=s;
        }
#ifdef PT_WITH_OPTIONS
        /* The real OPTIONS pages (3ds_poketouch_options.c), for a look at the sections: each through the incremental path first. */
        for(int page=0;page<CtrOptions_PageCount();++page) {
            CtrPokeTouchView t=s; char name[32];
            CtrOptions_Fill(&t,CtrOptions_PageBase(page)+(page==1?1:0)); t.optPressed=-1; t.optPagePressed=0;
            update(&old,&t); snprintf(name,sizeof(name),"opt_page%d",page+1); if(dir) ppm(dir,name);
        }
        update(&old,&s);
        if(wp) {
            /* Every text of OPTIONS against the room it has, with the game's real widths (PT_PREVIEW_WIDTHS): the label (the chosen row starts
             * 7 px further right), every value of every row (in the well between its nubs, 84 px; the levels of a row share the well), the
             * two note lines (the frame sample takes 60 px of them on its row) and the PAGE button's name. */
            int bad=0, selX=OPT_X+19, plainX=OPT_X+12, labelRight=OPT_X+OPT_W-OPT_BOX_W-2, noteW=NOTE_W_SIDE-12-13, frameNoteW=noteW-(FRAME_W+4);
            for(int row=0;row<CtrOptions_RowCount();++row) {
                const CtrOptionRow *r=CtrOptions_Row(row); char val[PT_OPT_VALUE_LEN];
                int lw=UiTextWidth(r->label,1), n=CtrOptions_Count(row);
                if(lw>labelRight-selX) { printf("FIT label '%s' %dpx > %d (chosen row)\n",r->label,lw,labelRight-selX); ++bad; }
                for(int k=0;k<(n>0?n:0)&&k<64;++k) {
                    int w;
                    CtrOptions_Set(row,k); CtrOptions_ValueText(row,val,(int)sizeof(val)); w=UiTextWidth(val,1);
                    if(CtrOptions_IsLevels(row)) { int seg=(OPT_BOX_W-9)/(n>PT_OPT_SEGS?PT_OPT_SEGS:n)-2; if(w>seg) { printf("FIT level '%s' of '%s' %dpx > %d\n",val,r->label,w,seg); ++bad; } }
                    else if(w>84) { printf("FIT value '%s' of '%s' %dpx > 84\n",val,r->label,w); ++bad; }
                }
                for(int d=0;d<2;++d) { int w=UiTextWidth(r->description[d],1), lim=(r->game==PT_OPT_FRAME&&!r->get)?frameNoteW:noteW;
                    if(w>lim) { printf("FIT note '%s' of '%s' %dpx > %d\n",r->description[d],r->label,w,lim); ++bad; } }
            }
            for(int page=0;page<CtrOptions_PageCount();++page) {
                CtrPokeTouchView t=s; int w; CtrOptions_Fill(&t,CtrOptions_PageBase(page)); w=UiTextWidth(t.optPageName,1);
                if(w>gCtrPokeTouchOptPage.w-8) { printf("FIT page button '%s' %dpx > %d\n",t.optPageName,w,gCtrPokeTouchOptPage.w-8); ++bad; }
            }
            (void)plainX; printf("FIT total %d\n",bad); assert(bad==0);
        }
#endif
        before=s;
        for(int row=0;row<7;++row) for(int zone=PT_OPT_ZONE_LABEL;zone<=PT_OPT_ZONE_NEXT;++zone) { s.optSelected=(uint8_t)row; s.optPressed=(int8_t)row; s.optZone=(uint8_t)zone; update(&old,&s); s.optPressed=-1; update(&old,&s); }
        for(int k=0;k<3;++k) { s.optPressed=4; s.optZone=(uint8_t)(PT_OPT_ZONE_SEG+k); update(&old,&s); s.optPressed=-1; s.optSegValue[4]=(uint8_t)k; update(&old,&s); }
        s.optPagePressed=1; update(&old,&s); s.optPagePressed=0; s.optPage=2; update(&old,&s); s.optPage=1;
        strcpy(s.optValue[3],"13:45"); update(&old,&s);
        s=before; SHOT("options2_again");
        s.optPage=0; strcpy(s.optPageName,"Game"); s.optSelected=0; strcpy(s.bar[0],"Type matchup"); strcpy(s.bar[1],"Shows how effective a move"); strcpy(s.bar[2],"will be on the foe.");
        SHOT("options1");
        /* The move to forget for a new one (Llama look): its rows, the cursor and a press move nothing but themselves. */
        {
            static const char *const mv[5]={"FLAMETHROWER","WING ATTACK","DRAGON CLAW","SLASH","HYPER BEAM"};
            static const char *const ty[5]={"FIRE","FLYING","DRAGON","NORMAL","NORMAL"};
            static const int8_t tn[5]={10,2,16,0,0};
            s.options=0; s.backVisible=0; memset(&s.learn,0,sizeof(s.learn)); s.learn.on=1; s.learn.pressed=-1; s.learn.species=6;
            strcpy(s.learn.nickname,"CHARIZARD"); strcpy(s.learn.level,"Lv50"); strcpy(s.learn.question,"Make it forget which move?");
            for(int i=0;i<PT_LEARN_ROWS;++i) { s.learn.row[i].move=(uint16_t)(i+1); s.learn.row[i].type=tn[i]; strcpy(s.learn.row[i].name,mv[i]); strcpy(s.learn.row[i].typeName,ty[i]); strcpy(s.learn.row[i].pp,"15/15"); strcpy(s.learn.row[i].power,"90"); strcpy(s.learn.row[i].accuracy,"100"); }
            strcpy(s.learn.desc,"A powerful fire attack that may burn the target.");
            s.learn.cursor=1; SHOT("learn");
            for(int i=0;i<PT_LEARN_ROWS;++i) { s.learn.cursor=(int8_t)i; update(&old,&s); s.learn.pressed=(int16_t)(PT_LEARN_HIT_ROW+i); update(&old,&s); s.learn.pressed=-1; update(&old,&s); }
            s.learn.cursor=4; SHOT("learn_new");
            {   /* the Poke Ball move to forget: rows in screen pixels */
                int keep=getenv("PT_STYLE")?atoi(getenv("PT_STYLE")):0;
                CtrPokeTouch_SetStyle(1); memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE; update(&old,&s);
                assert((CtrPokeTouch_LearnHit)(&s,150,40)==PT_LEARN_HIT_ROW && (CtrPokeTouch_LearnHit)(&s,150,34+25*4+5)==PT_LEARN_HIT_ROW+4);
                assert((CtrPokeTouch_LearnHit)(&s,40,60)==-1 && (CtrPokeTouch_LearnHit)(&s,150,28)==-1 && (CtrPokeTouch_LearnHit)(&s,150,170)==-1);
                s.learn.row[4].move=0; assert((CtrPokeTouch_LearnHit)(&s,150,34+25*4+5)==-1);   /* no new move, no row */
                s.learn.row[4].move=5;
                CtrPokeTouch_SetStyle(keep); memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE; update(&old,&s);
            }
            s.learn.on=0;
        }
        /* The move relearner's list (Llama): eight moves and CANCEL, five rows shown; the cursor, the scroll and a press go through the incremental path. */
        {
            static const char *const mv[8]={"Ember","Flamethrower","Slash","Dragon Claw","Fire Spin","Wing Attack","Scary Face","Hyper Beam"};
            static const char *const ty[8]={"Fire","Fire","Normal","Dragon","Fire","Flying","Normal","Normal"};
            static const int8_t tn[8]={10,10,0,16,10,2,0,0};
            CtrPokeTouchRelearn *r=&s.relearn; const int ball=getenv("PT_STYLE")!=NULL;   /* the rectangles below are the Embers ones; the Poke Ball ones are asserted after */
            s.options=0; s.backVisible=1; memset(&s.learn,0,sizeof(s.learn)); memset(r,0,sizeof(*r)); r->on=1; r->pressed=-1; r->species=6; r->count=8;
            strcpy(r->nickname,"Charizard"); strcpy(r->level,"50"); strcpy(r->question,"Teach which move to Charizard?");
            strcpy(r->desc,"A powerful fire attack that may burn the target.");
            for(int first=0; first<=4; first+=2) for(int cur=first; cur<first+PT_RL_ROWS && cur<=8; ++cur) {
                r->first=(uint8_t)first; r->cursor=(int8_t)cur;
                for(int i=0;i<PT_RL_ROWS;++i) {
                    int k=first+i; memset(&r->row[i],0,sizeof(r->row[i])); r->row[i].type=-1;
                    if(k<8) { r->row[i].move=(uint16_t)(k+1); r->row[i].type=tn[k]; strcpy(r->row[i].name,mv[k]); strcpy(r->row[i].typeName,ty[k]); strcpy(r->row[i].pp,"15"); strcpy(r->row[i].power,k==6?"---":"95"); strcpy(r->row[i].accuracy,"100"); }
                    else if(k==8) strcpy(r->row[i].name,"Cancel");
                }
                update(&old,&s); r->pressed=(int16_t)(PT_RL_HIT_ROW+(cur-first)); update(&old,&s); r->pressed=PT_RL_HIT_DOWN; update(&old,&s); r->pressed=-1; update(&old,&s);
                if(first==0&&cur==1) SHOT("relearn");
                if(first==2&&cur==4) SHOT("relearn_scroll");
                if(first==4&&cur==8) SHOT("relearn_cancel");
            }
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,110,35)==PT_RL_HIT_ROW && CtrPokeTouch_RelearnHit(&s,110,62)==PT_RL_HIT_ROW+1);
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,210,10)==PT_RL_HIT_UP && CtrPokeTouch_RelearnHit(&s,230,10)==PT_RL_HIT_DOWN && CtrPokeTouch_RelearnHit(&s,10,60)==-1);
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,110,30+27*4+3)==PT_RL_HIT_ROW+4);   /* first 4: rows 4..8 are listed, so row 4 (CANCEL) exists */
            r->first=7; r->cursor=7; update(&old,&s); if(!ball) assert(CtrPokeTouch_RelearnHit(&s,110,30+27*2+3)==-1);   /* no list row past CANCEL */
            /* Everything else FireRed shows in the relearner is the port's own picture over the dimmed list, never its viewport: the questions
             * (the cursor on YES or NO, a press), a long one, a message that waits for A, one that does not, and the bare backdrop while it is set up. */
            r->first=0; r->cursor=1;
            for(int i=0;i<PT_RL_ROWS;++i) {
                int k=i; memset(&r->row[i],0,sizeof(r->row[i])); r->row[i].type=-1;
                r->row[i].move=(uint16_t)(k+1); r->row[i].type=tn[k]; strcpy(r->row[i].name,mv[k]); strcpy(r->row[i].typeName,ty[k]); strcpy(r->row[i].pp,"15"); strcpy(r->row[i].power,"95"); strcpy(r->row[i].accuracy,"100");
            }
            r->pressed=-1; update(&old,&s);
            r->panel=PT_RL_PANEL_YESNO; strcpy(r->message,"Teach Flamethrower?"); r->menuCursor=0; update(&old,&s); SHOT("relearn_teach");
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,75,108)==PT_RL_HIT_YES && CtrPokeTouch_RelearnHit(&s,173,108)==PT_RL_HIT_NO);   /* one line of question: the buttons just under its window */
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,75,60)==-1 && CtrPokeTouch_RelearnHit(&s,75,126)==-1);
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,110,35)==-1 && CtrPokeTouch_RelearnHit(&s,210,10)==-1 && CtrPokeTouch_RelearnHit(&s,75,60)==-1);   /* the list behind answers nothing */
            r->menuCursor=1; update(&old,&s); SHOT("relearn_teach_no");
            r->pressed=PT_RL_HIT_NO; update(&old,&s); r->pressed=PT_RL_HIT_YES; update(&old,&s); r->pressed=-1; update(&old,&s);
            strcpy(r->message,"Charizard is trying to learn Flamethrower. But Charizard can't learn more than four moves. Delete an older move to make room for Flamethrower?");
            r->menuCursor=0; update(&old,&s); SHOT("relearn_make_room");
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,75,135)==PT_RL_HIT_YES && CtrPokeTouch_RelearnHit(&s,173,135)==PT_RL_HIT_NO && CtrPokeTouch_RelearnHit(&s,75,108)==-1);   /* five lines: lower */
            strcpy(r->message,"Stop learning Flamethrower?"); r->menuCursor=1; update(&old,&s); SHOT("relearn_stop");
            r->panel=PT_RL_PANEL_MESSAGE; r->tap=1; strcpy(r->message,"Charizard forgot Slash. And... Charizard learned Flamethrower."); update(&old,&s); SHOT("relearn_learned");
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,100,100)==PT_RL_HIT_MESSAGE && CtrPokeTouch_RelearnHit(&s,247,0)==PT_RL_HIT_MESSAGE && CtrPokeTouch_RelearnHit(&s,100,170)==-1);
            r->pressed=PT_RL_HIT_MESSAGE; update(&old,&s); r->pressed=-1; update(&old,&s);
            r->tap=0; strcpy(r->message,"Which move should be forgotten?"); update(&old,&s); SHOT("relearn_which");
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,100,100)==-1);                    /* nothing to answer while it prints or fades */
            r->panel=PT_RL_PANEL_BLANK; r->message[0]=0; update(&old,&s); SHOT("relearn_blank");
            if(!ball) assert(CtrPokeTouch_RelearnHit(&s,110,35)==-1 && CtrPokeTouch_RelearnHit(&s,75,108)==-1);
            /* The Poke Ball relearner (3ds_ball_learn_impl.h): the whole screen, its hit zones in screen pixels (what the style in use is). */
            {
                int keep=getenv("PT_STYLE")?atoi(getenv("PT_STYLE")):0; CtrPokeTouchRect y0,n0;
                CtrPokeTouch_SetStyle(1); memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE;
                r->on=1; r->panel=PT_RL_PANEL_LIST; r->first=0; r->cursor=1; r->count=8; r->pressed=-1; update(&old,&s);
                assert((CtrPokeTouch_RelearnHit)(&s,150,40)==PT_RL_HIT_ROW && (CtrPokeTouch_RelearnHit)(&s,150,62)==PT_RL_HIT_ROW+1);
                assert((CtrPokeTouch_RelearnHit)(&s,270,10)==PT_RL_HIT_UP && (CtrPokeTouch_RelearnHit)(&s,300,10)==PT_RL_HIT_DOWN && (CtrPokeTouch_RelearnHit)(&s,40,60)==-1);
                assert((CtrPokeTouch_RelearnHit)(&s,150,34+25*4+5)==PT_RL_HIT_ROW+4 && (CtrPokeTouch_RelearnHit)(&s,150,30)==-1);
                r->first=7; r->cursor=7; update(&old,&s); assert((CtrPokeTouch_RelearnHit)(&s,150,34+25*2+5)==-1 && (CtrPokeTouch_RelearnHit)(&s,150,34+25+5)==PT_RL_HIT_ROW+1);   /* CANCEL is the last row */
                r->first=0; r->cursor=1;
                strcpy(r->message,"Teach Flamethrower?"); r->panel=PT_RL_PANEL_YESNO; update(&old,&s);
                y0=BlButton(r,0); n0=BlButton(r,1);
                assert((CtrPokeTouch_RelearnHit)(&s,y0.x+5,y0.y+5)==PT_RL_HIT_YES && (CtrPokeTouch_RelearnHit)(&s,n0.x+5,n0.y+5)==PT_RL_HIT_NO);
                assert((CtrPokeTouch_RelearnHit)(&s,150,40)==-1 && (CtrPokeTouch_RelearnHit)(&s,270,10)==-1 && (CtrPokeTouch_RelearnHit)(&s,y0.x-3,y0.y+5)==-1);   /* the list behind answers nothing */
                strcpy(r->message,"Charizard is trying to learn Flamethrower. But Charizard can't learn more than four moves. Delete an older move to make room for Flamethrower?"); update(&old,&s);
                y0=BlButton(r,0); n0=BlButton(r,1); assert(y0.y>BlAsk(r).y+BlAsk(r).h && y0.y+y0.h<176);                   /* a longer question: lower, still above the band */
                assert((CtrPokeTouch_RelearnHit)(&s,y0.x+5,y0.y+5)==PT_RL_HIT_YES && (CtrPokeTouch_RelearnHit)(&s,n0.x+5,n0.y+5)==PT_RL_HIT_NO);
                r->panel=PT_RL_PANEL_MESSAGE; r->tap=1; update(&old,&s);
                assert((CtrPokeTouch_RelearnHit)(&s,100,100)==PT_RL_HIT_MESSAGE && (CtrPokeTouch_RelearnHit)(&s,300,170)==PT_RL_HIT_MESSAGE && (CtrPokeTouch_RelearnHit)(&s,100,185)==-1);
                r->tap=0; update(&old,&s); assert((CtrPokeTouch_RelearnHit)(&s,100,100)==-1);
                r->panel=PT_RL_PANEL_BLANK; update(&old,&s); assert((CtrPokeTouch_RelearnHit)(&s,150,40)==-1);
                r->panel=PT_RL_PANEL_LIST; r->message[0]=0;
                CtrPokeTouch_SetStyle(keep); memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE; update(&old,&s);
            }
            r->panel=PT_RL_PANEL_LIST; r->message[0]=0; update(&old,&s);
            r->on=0; s.backVisible=0;
        }
        /* The letter being read (Llama): the paper, its name and the writer; a long name and writer end in "...", no writer, no icon; each through the incremental path. */
        {
            CtrPokeTouchMail *m=&s.mail;
            s.options=0; s.backVisible=1; memset(m,0,sizeof(*m)); m->on=1; m->item=121; strcpy(m->name,"Orange Mail"); strcpy(m->from,"ASH");
            update(&old,&s); SHOT("mail");
            s.backEnabled=0; update(&old,&s); s.backEnabled=1; s.backPressed=1; update(&old,&s); s.backPressed=0; update(&old,&s);
            strcpy(m->name,"Glitter Mail Of The Long Name"); strcpy(m->from,"ABCDEFGHIJKLMNOPQRSTUVW"); update(&old,&s); SHOT("mail_long");
            m->item=0; m->from[0]=0; strcpy(m->name,"Mail"); update(&old,&s); SHOT("mail_bare");
            m->on=0; s.backVisible=0;
        }
        /* Easy Chat (Llama): the phrase, the groups, the letters, a list with its rail and strip, and the three questions; every change goes through the
         * incremental path (update compares it with the whole draw), and the hit tests are the mockup's rectangles. */
        {
            static const char *const w9[9]={"Hola","Eres","muy","fuerte","Vamos","a","luchar","otra","vez"};
            static const char *const gn[21]={"Pokemon","Trainer","Status","Battle","Greetings","People","Voices","Speech","Endings","Feelings","Conditions","Actions","Lifestyle","Hobbies","Time","Misc.","Adjectives","Events","Move 1","Move 2","Trendy"};
            static const char *const lw[12]={"Attack","Attract","Battle","Well done","Champion","Combat","Defeat","Dodge","Won","Hit","Leader","Fight"};
            CtrPokeTouchEasy *e=&s.ec;
            s.options=0; s.backVisible=0; s.viewport=0; memset(e,0,sizeof(*e)); e->on=1; e->pressed=-1; e->cursor=-1; e->footer=-1; e->cell=-1; e->letter=255;
            e->numWords=9; strcpy(e->title,"Write your message");
            for(int i=0;i<9;++i) strcpy(e->chip[i],w9[i]);
            e->cursor=6; SHOT("ec_edit");
            for(int c=0;c<9;++c) { e->cursor=(int8_t)c; update(&old,&s); e->pressed=(int16_t)(PT_EC_HIT_CHIP+c); update(&old,&s); e->pressed=-1; update(&old,&s); }
            strcpy(e->chip[3],"Hitmonchan Electabuzz"); e->chip[8][0]=0; e->cursor=3; SHOT("ec_edit_long");
            e->cursor=8; update(&old,&s); e->cursor=-1; e->footer=0; update(&old,&s);
            for(int f=0;f<3;++f) { e->footer=(int8_t)f; update(&old,&s); e->pressed=(int16_t)(PT_EC_HIT_DELETE+f); update(&old,&s); e->pressed=-1; update(&old,&s); }
            e->wantAlpha=1; e->pressed=PT_EC_HIT_MODE_ALPHA; update(&old,&s); e->pressed=-1; update(&old,&s); e->wantAlpha=0; update(&old,&s);
            strcpy(e->chip[8],"vez"); e->footer=-1; e->cursor=6; SHOT("ec_edit2");
            assert(CtrPokeTouch_EasyHit(&s,20,60)==PT_EC_HIT_CHIP && CtrPokeTouch_EasyHit(&s,20,85)==PT_EC_HIT_CHIP+5);
            assert(CtrPokeTouch_EasyHit(&s,12+4*59+3,85)==-1);   /* the tenth place has no chip */
            assert(CtrPokeTouch_EasyHit(&s,10,120)==PT_EC_HIT_MODE_GROUPS && CtrPokeTouch_EasyHit(&s,200,120)==PT_EC_HIT_MODE_ALPHA);
            assert(CtrPokeTouch_EasyHit(&s,10,215)==PT_EC_HIT_DELETE && CtrPokeTouch_EasyHit(&s,150,215)==PT_EC_HIT_CANCEL && CtrPokeTouch_EasyHit(&s,250,215)==PT_EC_HIT_CONFIRM);
            assert(CtrPokeTouch_EasyHit(&s,2,2)==-1 && CtrPokeTouch_EasyHit(&s,160,180)==-1);
            e->numWords=4; update(&old,&s); SHOT("ec_edit4");
            assert(CtrPokeTouch_EasyHit(&s,20,60)==PT_EC_HIT_CHIP && CtrPokeTouch_EasyHit(&s,250,60)==PT_EC_HIT_CHIP+1 && CtrPokeTouch_EasyHit(&s,20,90)==PT_EC_HIT_CHIP+2);
            e->numWords=9;
            /* the group menu: fourteen groups early in the game, then all 21 */
            e->screen=PT_EC_GROUP; e->groupCount=14; e->cursor=-1;
            for(int i=0;i<21;++i) strcpy(e->group[i],gn[i]);
            e->cell=3; SHOT("ec_groups14");
            e->groupCount=21; e->cell=20; update(&old,&s);
            for(int c=0;c<21;++c) { e->cell=(int8_t)c; update(&old,&s); e->pressed=(int16_t)(PT_EC_HIT_CELL+c); update(&old,&s); e->pressed=-1; update(&old,&s); }
            e->cell=3; SHOT("ec_groups");
            e->cell=PT_EC_CELL_TOGGLE; update(&old,&s); e->cell=PT_EC_CELL_BACK; e->pressed=PT_EC_HIT_CELL+PT_EC_CELL_BACK; update(&old,&s); e->pressed=-1; update(&old,&s);
            assert(CtrPokeTouch_EasyHit(&s,10,35)==PT_EC_HIT_CELL && CtrPokeTouch_EasyHit(&s,10,178)==PT_EC_HIT_CELL+20);
            assert(CtrPokeTouch_EasyHit(&s,90,178)==PT_EC_HIT_CELL+PT_EC_CELL_TOGGLE && CtrPokeTouch_EasyHit(&s,200,178)==PT_EC_HIT_CELL+PT_EC_CELL_BACK);
            e->groupCount=14; update(&old,&s); assert(CtrPokeTouch_EasyHit(&s,165,120)==-1 && CtrPokeTouch_EasyHit(&s,165,95)==PT_EC_HIT_CELL+10);
            /* the A-Z order: the letters as the game's keys lie (6, 6, 7, 7) */
            e->screen=PT_EC_LETTER; e->alpha=1; e->cell=7; SHOT("ec_letters");
            for(int c=0;c<26;++c) { e->cell=(int8_t)c; update(&old,&s); e->pressed=(int16_t)(PT_EC_HIT_CELL+c); update(&old,&s); e->pressed=-1; update(&old,&s); }
            assert(CtrPokeTouch_EasyHit(&s,10,35)==PT_EC_HIT_CELL && CtrPokeTouch_EasyHit(&s,10,64)==PT_EC_HIT_CELL+6 && CtrPokeTouch_EasyHit(&s,280,120)==PT_EC_HIT_CELL+25);
            assert(CtrPokeTouch_EasyHit(&s,100,35)==PT_EC_HIT_CELL+2 && CtrPokeTouch_EasyHit(&s,280,64)==-1);
            /* the letters Y and Z (cells 24 and 25) are not the A-Z / groups button and BACK (they had the same codes once, so a tap on Y or Z went
             * back to the groups or out of the screen) */
            {
                int toggle = 0, back = 0, y24 = 0, z25 = 0;

                for(int py=0; py<240; ++py)
                    for(int px=0; px<320; ++px)
                    {
                        int hit = CtrPokeTouch_EasyHit(&s,px,py);

                        toggle += hit==PT_EC_HIT_CELL+PT_EC_CELL_TOGGLE;
                        back += hit==PT_EC_HIT_CELL+PT_EC_CELL_BACK;
                        y24 += hit==PT_EC_HIT_CELL+24;
                        z25 += hit==PT_EC_HIT_CELL+25;
                    }
                assert(toggle > 0 && back > 0 && y24 > 0 && z25 > 0);
                assert(PT_EC_CELL_TOGGLE >= PT_EC_LETTERS && PT_EC_CELL_BACK > PT_EC_CELL_TOGGLE);
            }
            /* a group's words: 100 of them, six rows (twelve words) shown, the rail and the strip */
            e->screen=PT_EC_LIST; e->alpha=0; strcpy(e->listTitle,"Battle"); e->listCount=100; e->first=0; e->word=4; e->letter=0;
            for(int k=0;k<12;++k) strcpy(e->list[k],lw[k]);
            SHOT("ec_list");
            for(int first=0; first<=44; first+=11) {
                e->first=(uint16_t)first; e->word=(int16_t)(2*first+3); e->letter=(uint8_t)(first/4); update(&old,&s);
                e->pressed=PT_EC_HIT_RAIL; update(&old,&s); e->pressed=PT_EC_HIT_DOWN; update(&old,&s); e->pressed=PT_EC_HIT_STRIP; update(&old,&s); e->pressed=-1; update(&old,&s);
            }
            e->first=44; e->word=88; e->letter=25; SHOT("ec_list_end");
            strcpy(e->list[0],"Hitmonchan Electabuzz"); e->first=0; e->word=0; e->letter=0; SHOT("ec_list_long");
            e->listCount=5; e->first=0; e->word=2; for(int k=6;k<12;++k) e->list[k][0]=0; update(&old,&s); SHOT("ec_list_short");
            e->alpha=1; strcpy(e->listTitle,"C"); e->listCount=100; for(int k=0;k<12;++k) strcpy(e->list[k],lw[k]); e->letter=255; SHOT("ec_list_alpha");
            e->pressed=PT_EC_HIT_BACK; update(&old,&s); e->pressed=PT_EC_HIT_TOGGLE; update(&old,&s); e->pressed=PT_EC_HIT_PLACE; update(&old,&s); e->pressed=-1; update(&old,&s);
            e->alpha=0; e->listCount=100; update(&old,&s);
            assert(CtrPokeTouch_EasyHit(&s,10,35)==PT_EC_HIT_ROW && CtrPokeTouch_EasyHit(&s,140,35)==PT_EC_HIT_ROW+1 && CtrPokeTouch_EasyHit(&s,10,28+24*5+3)==PT_EC_HIT_ROW+10);
            assert(CtrPokeTouch_EasyHit(&s,265,35)==PT_EC_HIT_UP && CtrPokeTouch_EasyHit(&s,265,160)==PT_EC_HIT_DOWN && CtrPokeTouch_EasyHit(&s,265,100)==PT_EC_HIT_RAIL);
            assert(CtrPokeTouch_EasyHit(&s,300,100)==PT_EC_HIT_STRIP && CtrPokeTouch_EasyHit(&s,10,215)==PT_EC_HIT_BACK);
            assert(CtrPokeTouch_EasyHit(&s,100,215)==PT_EC_HIT_TOGGLE && CtrPokeTouch_EasyHit(&s,250,215)==PT_EC_HIT_PLACE);
            e->alpha=1; assert(CtrPokeTouch_EasyHit(&s,300,100)==-1); e->alpha=0;     /* the strip is for the groups' lists */
            /* the rail is a slider: 50 rows, six shown, so 44 can scroll; the thumb is 14 tall in the 100 px */
            assert(CtrPokeTouch_EasyRailTarget(e,48)==0 && CtrPokeTouch_EasyRailTarget(e,147)==44 && CtrPokeTouch_EasyRailTarget(e,0)==0 && CtrPokeTouch_EasyRailTarget(e,239)==44);
            {   int mid=CtrPokeTouch_EasyRailTarget(e,98); assert(mid>=21&&mid<=23);
                int prev=-1; for(int y=40;y<160;++y) { int t=CtrPokeTouch_EasyRailTarget(e,y); assert(t>=prev&&t>=0&&t<=44); prev=t; } }
            e->listCount=10; assert(CtrPokeTouch_EasyRailTarget(e,100)==-1); e->listCount=100;   /* nothing to scroll */
            assert(CtrPokeTouch_EasyStripLetter(290,35)==0 && CtrPokeTouch_EasyStripLetter(305,35)==13 && CtrPokeTouch_EasyStripLetter(290,152)==12);
            assert(CtrPokeTouch_EasyStripLetter(305,152)==25 && CtrPokeTouch_EasyStripLetter(270,100)==-1 && CtrPokeTouch_EasyStripLetter(290,10)==-1);
            {   int prev=-1; for(int y=28;y<168;++y) { int l=CtrPokeTouch_EasyStripLetter(290,y); assert(l>=0&&l<=12&&l>=prev); prev=l; } }
            /* the game's three questions over the dimmed phrase, the game's cursor on NO (or YES) */
            e->screen=PT_EC_EDIT; e->cursor=-1; e->footer=1; update(&old,&s);
            for(int a=PT_EC_ASK_QUIT;a<=PT_EC_ASK_CONFIRM;++a) {
                e->ask=(uint8_t)a; strcpy(e->ask1,a==PT_EC_ASK_QUIT?"Quit editing?":a==PT_EC_ASK_DELETE?"All the text being edited will":"Your message");
                strcpy(e->ask2,a==PT_EC_ASK_DELETE?"be deleted. Is that okay?":a==PT_EC_ASK_CONFIRM?"is as shown. Okay?":"");
                e->askCursor=(uint8_t)(a!=PT_EC_ASK_CONFIRM); if(a==PT_EC_ASK_QUIT) SHOT("ec_ask"); else update(&old,&s);
                e->pressed=PT_EC_HIT_YES; update(&old,&s); e->pressed=-1; e->askCursor^=1; update(&old,&s);
            }
            assert(CtrPokeTouch_EasyHit(&s,60,130)==PT_EC_HIT_YES && CtrPokeTouch_EasyHit(&s,180,130)==PT_EC_HIT_NO && CtrPokeTouch_EasyHit(&s,5,5)==-1 && CtrPokeTouch_EasyHit(&s,20,60)==-1);
            strcpy(e->ask1,"Stop giving the Pokemon Mail to that other one?"); e->ask2[0]=0; SHOT("ec_ask_long");
            e->ask=0; update(&old,&s);
            e->on=0; update(&old,&s);          /* the screen closes: what was under it is drawn whole again */
        }
        CtrPokeTouchView keepOpt=s;
        /* Llama: the Pokedex (menu, list, habitats, category, page) and the Trainer Card note; each through the incremental path (a cursor
         * move, a press, a page turn) and then written. */
        s.options=0; s.backVisible=1; s.backEnabled=1; memset(s.bar,0,sizeof(s.bar));
        {
            CtrPokeTouchDex *d=&s.dex; memset(d,0,sizeof(*d)); d->on=1; d->state=PT_DEX_STATE_MENU; d->pressed=-1; d->national=1;
            d->seen[0]=142; d->owned[0]=118; d->seen[1]=251; d->owned[1]=203;
            d->menuCount=8; d->menuCursor=1;
            d->menu[0].id=PT_DEX_ID_HEADER; d->menu[1].id=PT_DEX_ID_KANTO; strcpy(d->menu[1].name,"Kanto");
            d->menu[2].id=PT_DEX_ID_NATIONAL; strcpy(d->menu[2].name,"National"); d->menu[3].id=PT_DEX_ID_CANCEL; strcpy(d->menu[3].name,"CLOSE POKEDEX");
            d->menu[4].id=PT_DEX_ID_HEADER; d->menu[5].id=0; strcpy(d->menu[5].name,"GRASSLAND POK\xC3\xA9MON"); d->menu[6].id=1; strcpy(d->menu[6].name,"FOREST POK\xC3\xA9MON");
            d->menu[7].id=2; d->menu[7].locked=1; strcpy(d->menu[7].name,"WATER'S EDGE POK\xC3\xA9MON");
            strcpy(s.bar[0],"Kanto"); strcpy(s.bar[1],"Your Pokemon by number");
            SHOT("dex_menu");
            if(getenv("PT_STYLE")) {   /* the Poke Ball Pokedex: tabs across the top, in screen pixels */
                assert(CtrPokeTouch_DexHit(&s,50,15)==PT_DEX_HIT_TAB && CtrPokeTouch_DexHit(&s,160,15)==PT_DEX_HIT_TAB+1 && CtrPokeTouch_DexHit(&s,260,15)==PT_DEX_HIT_TAB+2);
                assert(CtrPokeTouch_DexHit(&s,3,15)==-1 && CtrPokeTouch_DexHit(&s,160,175)==-1);
            }
            d->menuCursor=2; update(&old,&s); d->pressed=PT_DEX_HIT_ITEM+2; update(&old,&s); d->pressed=-1; d->menuCursor=3; update(&old,&s); SHOT("dex_menu_close");
            if(getenv("PT_STYLE"))
                assert(CtrPokeTouch_DexHit(&s,100,148)==PT_DEX_HIT_ITEM+1 && CtrPokeTouch_DexHit(&s,260,148)==PT_DEX_HIT_ITEM+2 && CtrPokeTouch_HitBack(286,192));   /* the two cards; CLOSE is the button */
            d->menuCursor=5; SHOT("dex_habitats"); d->menuCursor=7; update(&old,&s); d->menuCursor=6; update(&old,&s);
            d->state=PT_DEX_STATE_LIST; d->listCount=151; d->listFirst=1; d->listCursor=3; d->order=0;
            static const char *const nm[PT_DEX_ROWS]={"IVYSAUR","VENUSAUR","CHARMANDER","CHARMELEON","CHARIZARD"};
            for(int i=0;i<PT_DEX_ROWS;++i) { d->row[i].number=(uint16_t)(2+i); d->row[i].species=(uint16_t)(2+i); d->row[i].flags=(uint8_t)(i==4?1:3); strcpy(d->row[i].name,nm[i]); }
            d->sel=d->row[2]; d->type[0]=9; d->type[1]=-1; strcpy(d->typeName[0],"FIRE");
            SHOT("dex_list");
            if(getenv("PT_STYLE")) {   /* five rows from y 30, 28 apart; the arrows beside them; the side panel is not a button */
                assert(CtrPokeTouch_DexHit(&s,100,40)==PT_DEX_HIT_ROW && CtrPokeTouch_DexHit(&s,100,150)==PT_DEX_HIT_ROW+4);
                assert(CtrPokeTouch_DexHit(&s,194,50)==PT_DEX_HIT_UP && CtrPokeTouch_DexHit(&s,194,120)==PT_DEX_HIT_DOWN && CtrPokeTouch_DexHit(&s,270,60)==-1);
            }
            d->listCursor=4; d->type[1]=2; strcpy(d->typeName[1],"FLYING"); d->sel=d->row[3]; update(&old,&s);
            d->pressed=PT_DEX_HIT_ROW+1; update(&old,&s); d->pressed=-1; d->listFirst=0; update(&old,&s);
            d->state=PT_DEX_STATE_CATEGORY; d->slots=4; d->slot=1; d->canPrev=0; d->canNext=1; d->page=1; d->pages=2;
            for(int i=0;i<4;++i) { d->mon[i]=d->row[i]; }
            SHOT("dex_category");
            if(getenv("PT_STYLE")) {   /* four slots in two columns, the arrows at the right (PREV off here) */
                assert(CtrPokeTouch_DexHit(&s,50,40)==PT_DEX_HIT_SLOT && CtrPokeTouch_DexHit(&s,180,40)==PT_DEX_HIT_SLOT+1);
                assert(CtrPokeTouch_DexHit(&s,50,120)==PT_DEX_HIT_SLOT+2 && CtrPokeTouch_DexHit(&s,180,120)==PT_DEX_HIT_SLOT+3);
                assert(CtrPokeTouch_DexHit(&s,270,120)==PT_DEX_HIT_NEXT && CtrPokeTouch_DexHit(&s,270,40)==-1);
            }
            d->slot=2; update(&old,&s); d->pressed=PT_DEX_HIT_SLOT+3; update(&old,&s); d->pressed=-1;
            d->state=PT_DEX_STATE_PAGE; d->sel=d->row[4]; d->sel.flags=3; d->height=17; d->weight=905; strcpy(d->kind,"FLAME POK\xC3\xA9MON");
            strcpy(d->desc,"Spits fire that is hot enough to melt boulders. Known to cause forest fires unintentionally.");
            SHOT("dex_page");
            {   /* AREA and CRY: lower right of the card; in the Poke Ball style two of the keys over the data */
                int ax=getenv("PT_STYLE")?228:170, cx=getenv("PT_STYLE")?278:215, by=getenv("PT_STYLE")?16:132;
                assert(CtrPokeTouch_DexHit(&s,ax,by)==PT_DEX_HIT_AREA && CtrPokeTouch_DexHit(&s,cx,by)==PT_DEX_HIT_CRY);
                assert(CtrPokeTouch_DexHit(&s,ax,getenv("PT_STYLE")?60:150)==-1 && CtrPokeTouch_DexHit(&s,100,by)==-1 && CtrPokeTouch_DexHit(&s,ax,176)==-1);
            }
            d->pressed=PT_DEX_HIT_CRY; update(&old,&s); d->pressed=PT_DEX_HIT_AREA; update(&old,&s); d->pressed=-1; d->added=1; update(&old,&s); d->added=0;
        }
        s.dex.on=0;
        {
            CtrPokeTouchCard *c=&s.card; memset(c,0,sizeof(*c)); c->on=1; strcpy(c->name,"RICK"); strcpy(c->label[0],"NAME: "); strcpy(c->label[1],"IDNo."); strcpy(c->label[2],"MONEY");
            strcpy(c->label[3],"\xC2\xA5"); strcpy(c->label[4],"POK\xC3\xA9" "DEX"); strcpy(c->label[5],"TIME"); c->id=12345; c->money=128450; c->hasDex=1; c->caught=118; c->hours=47; c->minutes=5; c->stars=2; c->badges=0x1f;
            strcpy(s.bar[0],"TRAINER CARD"); strcpy(s.bar[1],"Tap the card to turn it.");
            SHOT("card_front"); c->pressed=1; update(&old,&s); c->pressed=0; c->back=1; c->rows=2; strcpy(c->row[0].label,"HALL OF FAME"); strcpy(c->row[0].value,"3"); strcpy(c->row[1].label,"LINK BATTLES"); strcpy(c->row[1].value,"0/0"); update(&old,&s);
            /* Another player's card (a link): its back asks to be closed, and the Union Room's wait shows FireRed's text as the note. */
            c->link=1; c->back=0; strcpy(c->name,"LEAF"); SHOT("card_link_front");
            c->back=1; SHOT("card_link_back");
            strcpy(c->note,"Waiting for the other TRAINER to finish reading..."); SHOT("card_link_wait"); c->note[0]=0; c->link=0;
            c->on=0;
        }
        s=keepOpt;
        /* The look page: three look rows and the preview card. */
        s.optPage=3; strcpy(s.optPageName,"LOOKS"); s.optCount=4; memset(s.optSwitch,0,sizeof(s.optSwitch)); memset(s.optSegCount,0,sizeof(s.optSegCount));
        strcpy(s.optLabel[0],"EXP SHARE"); s.optSegCount[0]=3; s.optSegValue[0]=1; strcpy(s.optSegName[0][0],"OFF"); strcpy(s.optSegName[0][1],"HALF"); strcpy(s.optSegName[0][2],"ALL");
        strcpy(s.optLabel[1],"Red look"); strcpy(s.optValue[1],"GOLD HGSS"); strcpy(s.optLabel[2],"Leaf look"); strcpy(s.optValue[2],"MAY HGSS"); strcpy(s.optLabel[3],"Rival look"); strcpy(s.optValue[3],"SILVER");
        s.optSelected=2; s.optLook.on=1; s.optLook.has=1; strcpy(s.optLook.name,"MAY HGSS"); strcpy(s.optLook.credit,"Made by DiegoWT");
        for(int i=0;i<512;++i) s.optLook.tiles[i]=(uint8_t)(i*7);
        for(int i=1;i<16;++i) s.optLook.palette[i]=(uint16_t)(i*0x0421);
        strcpy(s.bar[0],"Leaf look"); strcpy(s.bar[1],"How Leaf looks."); strcpy(s.bar[2],"Looks from the Builder.");
        SHOT("options_look");
        /* The Nuzlocke page (the three optional rules, sentence case). */
        { CtrPokeTouchView keep=s; s.home=0; s.options=1; s.optPageCount=5; s.optPage=4; strcpy(s.optPageName,"Nuzlocke"); s.optCount=3; s.optLook.on=0; s.optLook.has=0; memset(s.optSwitch,0,sizeof(s.optSwitch)); memset(s.optSegCount,0,sizeof(s.optSegCount));
          strcpy(s.optLabel[0],"Duplicates"); strcpy(s.optLabel[1],"Shiny clause"); strcpy(s.optLabel[2],"Level caps"); s.optSwitch[0]=2; s.optSwitch[1]=1; s.optSwitch[2]=2; s.optSelected=1;
          strcpy(s.bar[0],"Shiny clause"); strcpy(s.bar[1],"A shiny Pokemon does not"); strcpy(s.bar[2],"use up the area.");
          SHOT("options_nuzlocke"); s=keep; }
        /* The chosen row moves over the rows above the window (its ring lies on its neighbours, and on the 2 px gap above the window). */
        for(int row=0;row<4;++row) { s.optSelected=(uint8_t)row; update(&old,&s); s.optPressed=(int8_t)row; s.optZone=PT_OPT_ZONE_NEXT; update(&old,&s); s.optPressed=-1; update(&old,&s); }
        s.optSelected=3; update(&old,&s); s.optSelected=0; update(&old,&s); s.optSelected=2; update(&old,&s);
        /* SAVE: the four states of the mockup (the incremental path first: each must equal a full redraw). */
        memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE;
        s.options=0; s.optCount=0; s.optPage=0; s.optPageCount=0; s.optSelected=0; s.optLook.on=0; s.backVisible=0; s.backEnabled=0;
        memset(s.optSwitch,0,sizeof(s.optSwitch)); memset(s.optSegCount,0,sizeof(s.optSegCount)); memset(s.optLabel,0,sizeof(s.optLabel)); memset(s.optValue,0,sizeof(s.optValue));
        s.save=1; s.saveBadges=5; s.saveDex=87; s.saveHasDex=1; s.saveHours=42; s.saveMinutes=7; s.saveMoney=123456; s.saveSel=1; s.savePressed=PT_SAVE_NONE;
        s.playerFemale=0; s.saveState=SAVE_CONFIRM; strcpy(s.bar[0],"Save your game?"); s.bar[1][0]=0; s.bar[2][0]=0;
        SHOT("save_confirm");
        s.saveSel=0; SHOT("save_confirm_yes"); s.savePressed=PT_SAVE_FIRST; SHOT("save_confirm_yes_pressed"); s.savePressed=PT_SAVE_NONE; s.saveSel=1;
        s.saveState=SAVE_WRITING; strcpy(s.bar[0],"Saving..."); strcpy(s.bar[1],"Don't turn off the power."); SHOT("save_writing");
        s.saveState=SAVE_SUCCESS; strcpy(s.bar[0],"Game saved!"); s.bar[1][0]=0; SHOT("save_saved");
        s.saveState=SAVE_ERROR; strcpy(s.bar[0],"Could not save."); strcpy(s.bar[1],"Try again."); SHOT("save_error");
        s.saveMinutes=8; s.saveMoney=999999; s.saveBadges=8; s.playerFemale=1; strcpy(s.playerName,"Leaf"); update(&old,&s); SHOT("save_error_changed");
        /* A choice of the field (3ds_field_choice_impl.h): flame row with the ring and cursor, the question in the window; the cursor moves incrementally. */
        memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE;
        s.save=0; s.saveState=0; s.viewport=0; s.backVisible=0; s.choice.on=1; s.choice.count=2; s.choice.cols=0; s.choice.cursor=0; s.choice.pressed=-1;
        strcpy(s.choice.label[0],"YES"); strcpy(s.choice.label[1],"NO"); strcpy(s.choice.prompt,"Would you like to buy this?");
        strcpy(s.bar[0],""); s.bar[1][0]=0;
        update(&old,&s); SHOT("choice_yesno"); if(sStyleBall) { assert(sBallFull); assert((CtrPokeTouch_ChoiceHit)(&s,150,110)==PT_CHOICE_HIT_ROW); assert((CtrPokeTouch_ChoiceHit)(&s,150,150)==PT_CHOICE_HIT_ROW+1); assert((CtrPokeTouch_ChoiceHit)(&s,150,50)==-1); assert((CtrPokeTouch_ChoiceHit)(&s,10,110)==-1);   /* raw lower-screen coordinates */ } s.choice.cursor=1; update(&old,&s); s.choice.pressed=PT_CHOICE_HIT_ROW; update(&old,&s); s.choice.pressed=-1; s.choice.cursor=0; update(&old,&s);
        s.choice.count=6; for(int k=0;k<6;++k) snprintf(s.choice.label[k],sizeof(s.choice.label[k]),"CHOICE %d",k+1);
        s.choice.cursor=3; update(&old,&s); SHOT("choice_six"); s.choice.cursor=5; update(&old,&s);
        /* The Union Room's wait for the others (3ds_bottom_union_impl.h): START and CANCEL, then CANCEL alone; each text fits its button / the note. */
        { const char *wait[2]={CTR_TR("START","EMPEZAR","START"),CTR_TR("CANCEL","CANCELAR","ABBRECHEN")}; s.choice.count=2; s.choice.cols=1; s.choice.cursor=0; s.choice.pressed=-1;
          for(int k=0;k<2;++k) snprintf(s.choice.label[k],sizeof(s.choice.label[k]),"%s",wait[k]);
          snprintf(s.choice.prompt,sizeof(s.choice.prompt),"%s",CTR_TR("Everyone is here. START begins.","Ya est\xC3\xA1n todos. EMPEZAR comienza.","Alle sind da. START beginnt.")); update(&old,&s); SHOT("union_wait_start");
          s.choice.count=1; snprintf(s.choice.label[0],sizeof(s.choice.label[0]),"%s",CTR_TR("CANCEL","CANCELAR","ABBRECHEN")); snprintf(s.choice.prompt,sizeof(s.choice.prompt),"%s",CTR_TR("1 player is missing.","Falta 1 jugador.","Es fehlt 1 Spieler."));
          update(&old,&s); SHOT("union_wait_cancel"); }
        /* The trade's choice of a Pokemon (3ds_field_trade_impl.h): the two parties as cards, a tab each, CANCEL; every card and button is where its hit test finds it. */
        {
            static const char *const nm[6]={"GROUDON","CHARIZARD","PIKACHU","ONIX","LAPRAS","SNORLAX"};
            CtrPokeTouchTrade *t=&s.trade;
            memset(t,0,sizeof(*t)); t->on=1; t->side=0; t->cursor=0;
            for(int side=0;side<2;++side) for(int i=0;i<6;++i) {
                memset(t->name[side][i],0xff,sizeof(t->name[side][i]));
                if(side==1 && i>=4) continue;                                    /* the partner has four Pokemon */
                t->mon[side][i].species=(uint16_t)(1+i+side*20); t->mon[side][i].personality=1234u+i;
                t->mon[side][i].egg=(side==1 && i==3);
                t->level[side][i]=(uint8_t)(100-i*12); t->hp[side][i]=(uint8_t)(i==3?0:100-i*20);
                for(int c=0;c<8 && nm[i][c];++c) t->name[side][i][c]=(uint8_t)(0xBB+(nm[i][c]-'A'));   /* FireRed's capital letters */
            }
            memset(t->partner,0xff,sizeof(t->partner)); t->partner[0]=(uint8_t)(0xBB+'R'-'A'); t->partner[1]=(uint8_t)(0xD5+'i'-'a'); t->partner[2]=(uint8_t)(0xD5+'c'-'a'); t->partner[3]=(uint8_t)(0xD5+'k'-'a');
            snprintf(s.choice.prompt,sizeof(s.choice.prompt),"%s",CTR_TR("Choose a Pokemon to trade.","Elige un PokÃ©mon para el intercambio.","WÃ¤hle ein PokÃ©mon zum Tauschen."));
            s.choice.count=0; s.choice.pressed=-1;
            update(&old,&s); SHOT("trade_yours");
            t->cursor=2; s.choice.pressed=PT_CHOICE_HIT_ROW+2; update(&old,&s); s.choice.pressed=-1;
            t->side=1; t->cursor=7; update(&old,&s); SHOT("trade_theirs");
            t->cursor=12; update(&old,&s); SHOT("trade_cancel");
            t->side=0; t->cursor=0; update(&old,&s);
            /* hit tests: the cards where the Pokemon are, the tabs, CANCEL, nothing elsewhere or on an empty place of the partner's party */
            for(int k=0;k<6;++k) { int found=0; for(int y=0;y<240&&!found;++y) for(int x=0;x<320;++x) if(CtrPokeTouch_ChoiceHit(&s,x,y)==PT_CHOICE_HIT_ROW+k) { found=1; break; } assert(found); }
            for(int code=PT_TRADE_TAB_YOURS;code<=PT_TRADE_CANCEL;++code) { int found=0; for(int y=0;y<240&&!found;++y) for(int x=0;x<320;++x) if(CtrPokeTouch_ChoiceHit(&s,x,y)==PT_CHOICE_HIT_ROW+code) { found=1; break; } assert(found); }
            assert(CtrPokeTouch_ChoiceHit(&s,0,0)==-1);
            t->side=1; { int found=0; for(int y=0;y<240&&!found;++y) for(int x=0;x<320;++x) if(CtrPokeTouch_ChoiceHit(&s,x,y)==PT_CHOICE_HIT_ROW+5) { found=1; break; } assert(!found); }
            memset(&s.trade,0,sizeof(s.trade));
        }
        /* The chat's keyboard (3ds_field_chat_impl.h): FireRed's 5 x 10 grid on its side, tabs, the message, three buttons; every key and button is found by its hit test. */
        {
            CtrPokeTouchChat *t=&s.chat;
            memset(t,0xff,sizeof(*t)); t->on=1; t->page=0; t->length=5; s.choice.pressed=-1; s.choice.count=0;
            for(int i=0;i<5;++i) t->msg[i]=(uint8_t)(0xBB+i);
            t->msg[5]=0xff;
            for(int row=0;row<10;++row) for(int col=0;col<5;++col) {
                if(row==5 && col>0) continue;                                      /* the Z row has one key */
                t->key[row][col][0]=(uint8_t)(0xBB+(row*5+col)%26); t->key[row][col][1]=0xff; t->key[row][col][2]=0xff;
            }
            update(&old,&s); SHOT("chat_keys");
            s.choice.pressed=PT_CHOICE_HIT_ROW+7; update(&old,&s); s.choice.pressed=-1;
            t->page=3; for(int row=0;row<10;++row) { memset(t->reg[row],0xff,sizeof(t->reg[row])); if(row<7) { for(int c=0;c<9;++c) t->reg[row][c]=(uint8_t)(0xD5+(row+c)%26); } }
            update(&old,&s); SHOT("chat_saved");
            t->page=0; t->length=0; t->msg[0]=0xff; update(&old,&s); SHOT("chat_empty");
            /* What everybody said: the last three in the note under the keyboard, all of them behind the CHAT tab in place of the keys (which are then no hit). */
            t->logOpen=0; t->logCount=0; update(&old,&s); SHOT("chat_log_none");
            for(int i=0;i<PT_CHAT_LOG;++i) {
                memset(t->logName[i],0xff,sizeof(t->logName[i])); memset(t->logText[i],0xff,sizeof(t->logText[i]));
                t->logKind[i]=(uint8_t)(i==0?PT_CHAT_JOINED:i==4?PT_CHAT_LEFT:PT_CHAT_SAID);
                for(int c=0;c<4;++c) t->logName[i][c]=(uint8_t)(0xBB+i+c);
                for(int c=0;c<12;++c) t->logText[i][c]=(uint8_t)(0xD5+(i*3+c)%26);
            }
            t->logCount=1; update(&old,&s); SHOT("chat_log_one");
            t->logCount=PT_CHAT_LOG; update(&old,&s); SHOT("chat_log_note");
            t->logOpen=1; update(&old,&s); SHOT("chat_log_open");
            { int tab=0,key=0; for(int y=0;y<240;++y) for(int x=0;x<320;++x) { int h=CtrPokeTouch_ChoiceHit(&s,x,y); if(h==PT_CHOICE_HIT_ROW+PT_CHAT_LOG_TAB) tab=1; if(h>=PT_CHOICE_HIT_ROW && h<PT_CHOICE_HIT_ROW+50) key=1; }
              assert(tab && !key); }
            s.choice.pressed=PT_CHOICE_HIT_ROW+PT_CHAT_LOG_TAB; update(&old,&s); s.choice.pressed=-1;
            t->logCount=0; update(&old,&s); SHOT("chat_log_open_none");
            t->logOpen=0; t->logCount=PT_CHAT_LOG; update(&old,&s);
            { int key=0; for(int y=0;y<240;++y) for(int x=0;x<320;++x) { int h=CtrPokeTouch_ChoiceHit(&s,x,y); if(h>=PT_CHOICE_HIT_ROW && h<PT_CHOICE_HIT_ROW+50) key=1; } assert(key); }
            t->logCount=0;
            for(int code=0;code<=PT_CHAT_QUIT;++code) { int found=0; if(code>=50 && code<PT_CHAT_TAB) continue; if(code<50 && (code/5==5) && code%5>0) continue;
                for(int y=0;y<240&&!found;++y) for(int x=0;x<320;++x) if(CtrPokeTouch_ChoiceHit(&s,x,y)==PT_CHOICE_HIT_ROW+code) { found=1; break; }
                if(!found) printf("CHAT hit %d missing\n",code);
                assert(found); }
            assert(CtrPokeTouch_ChoiceHit(&s,0,0)==-1);
            memset(&s.chat,0,sizeof(s.chat));
        }
        s.choice.on=0;
        (void)before;
    }
    v.save=0; v.home=1; v.backVisible=1; update(&old,&v);
    v.backEnabled=1; update(&old,&v); v.backPressed=1; update(&old,&v);
#ifndef PT_BASELINE
    {
        /* HOME's pieces over the map (the Llama mockup's): the region ribbon, the player's icon, the chosen destination's ring and its name on a window.
         * Every move, blink and rename goes through the incremental path, which update() compares with a full redraw. */
        CtrPokeTouchView h={0}; CtrPokeTouchRect ring, label;
        int cells[][2]={{10,8},{11,8},{11,5},{0,0},{21,14},{21,0},{0,14},{5,7}};
        richArt=1; iconArt=1; sPlayer.key=-1; sMap.group=-1;
        h.selected=h.pressed=PT_NONE; h.optPressed=-1; h.home=1; h.playerX=h.playerY=h.cursorX=h.cursorY=-1;
        for(int i=0;i<PT_COUNT;++i) h.enabled[i]=1;
        strcpy(h.playerName,"Rick"); strcpy(h.bar[0],"TEST MAP");
        memset(&old,0,sizeof(old)); old.selected=old.pressed=PT_NONE; old.optPressed=-1;
        h.mapOpen=3; h.mapZoom=0; h.mapCX=384; h.mapCY=288;
        update(&old,&h);                                                                 /* the map is not built: the sea's blue and the ribbon */
        { int steps=0;  while(!CtrPokeTouch_MapPrepare(0,0)) assert(++steps<200); assert(steps>5 && HmDone() && sHmOrbN==5 && sHmPalN>20 && sHmPalN<=255); }
        h.mapReady=1; update(&old,&h);                                                   /* built: the picture appears */
        assert(at(PT_HOME_X+100,PT_HOME_Y+80)!=C_MAP_WAIT);
        h.playerX=5; h.playerY=5; update(&old,&h);                                      /* the player appears */
        h.cursorX=10; h.cursorY=8; strcpy(h.bar[0],"VERMILION CITY"); update(&old,&h);    /* a destination: ring, name */
        assert(RingRect(&h,&ring) && ring.w==ring.h && ring.w>=24 && (ring.w&1)==0 && LabelRect(&h,&label) && label.h==21 && label.w==UiTextWidth("VERMILION CITY",1)+18);
        assert(label.y+label.h+3==ring.y || label.y==ring.y+ring.h+3 || label.y>=PT_HOME_Y+3);
        assert(at(ring.x+ring.w/2,ring.y)==UI_RGB(138,22,16) || at(ring.x+ring.w/2-1,ring.y)==UI_RGB(138,22,16));   /* the ring's dark edge at its top */
        if(getenv("PT_PREVIEW_DIR")) ppm(getenv("PT_PREVIEW_DIR"),"home_cursor");
        h.cursorFrame=1; update(&old,&h); h.cursorFrame=0; update(&old,&h);              /* the ring blinks */
        /* The zone's Pokemon in the note: unseen, seen and caught slots (and the water-only wording), then gone again. */
        { CtrPokeTouchView z=h; z.cursorX=z.cursorY=-1; strcpy(z.bar[0],"ROUTE 24"); strcpy(z.bar[1],"KANTO"); update(&old,&z);
          z.zoneN=PT_ZONE_MAX; for(int i=0;i<PT_ZONE_MAX;++i){ z.zoneSpecies[i]=(uint16_t)(16+i); z.zoneFlags[i]=(uint8_t)(i%3); } update(&old,&z);
          if(getenv("PT_PREVIEW_DIR")) ppm(getenv("PT_PREVIEW_DIR"),"home_zone");
          z.zoneWater=1; z.zoneN=3; update(&old,&z); z.flyOk=1; update(&old,&z); z.flyOk=0; z.zoneN=0; z.zoneWater=0; update(&old,&z);
          h=z; h.cursorX=10; h.cursorY=8; strcpy(h.bar[0],"VERMILION CITY"); update(&old,&h); }
        /* Nowhere wild after the League: each postgame step, then the national Pokedex bar. */
        { CtrPokeTouchView z=h; z.cursorX=z.cursorY=-1; strcpy(z.bar[0],"PALLET TOWN"); strcpy(z.bar[1],"KANTO"); update(&old,&z);
          for(int st=1; st<=4; ++st) { z.homeStage=(uint8_t)st; z.homeDex=(uint16_t)(st*77); update(&old,&z); if(st==4 && getenv("PT_PREVIEW_DIR")) ppm(getenv("PT_PREVIEW_DIR"),"home_dexbar"); }
          z.homeStage=0; z.homeDex=0; update(&old,&z); h=z; }
        /* The status panel: opened, a speed chosen, a Repel used (the plate then shows it), closed. */
        { CtrPokeTouchView z=h; z.cursorX=z.cursorY=-1; strcpy(z.bar[0],"ROUTE 24"); z.homeMoney=8200; z.homeTurbo=2;
          for(int k=0;k<3;++k){ z.homeRepelItem[k]=(uint16_t)(1+k); z.homeRepelHave[k]=(uint16_t)(4-2*k); }
          update(&old,&z); assert(CtrPokeTouch_HomeLayout());
          assert(CtrPokeTouch_HomeStatusHit(70,10) && CtrPokeTouch_HomeStatusHit(10,10)==(sStyleBall!=0) && !CtrPokeTouch_HomeStatusHit(190,10));   /* the Poke Ball plate takes BACK's place on HOME */
          z.homePanel=1; update(&old,&z); if(getenv("PT_PREVIEW_DIR")) ppm(getenv("PT_PREVIEW_DIR"),"home_panel");
          /* An Egg in the party: its steps under the money, then "hatching soon", then no Egg (the line goes). */
          z.homeEggSteps=1234; update(&old,&z); if(getenv("PT_PREVIEW_DIR")) ppm(getenv("PT_PREVIEW_DIR"),"home_panel_egg");
          z.homeEggSteps=200; update(&old,&z); if(getenv("PT_PREVIEW_DIR")) ppm(getenv("PT_PREVIEW_DIR"),"home_panel_egg_soon");
          z.homeEggSteps=0; update(&old,&z);
          assert(CtrPokeTouch_HomePanelHit(100,60)==PT_PANEL_NONE && CtrPokeTouch_HomePanelHit(20,120)==PT_PANEL_OUT);
          { int seen[7]={0}; for(int y=44;y<192;++y) for(int x=44;x<276;++x){ int t=CtrPokeTouch_HomePanelHit(x,y);
              if(t>=PT_PANEL_TURBO&&t<PT_PANEL_TURBO+4) { seen[t-PT_PANEL_TURBO]=1; }
              else if(t>=PT_PANEL_REPEL&&t<PT_PANEL_REPEL+3) { seen[4+t-PT_PANEL_REPEL]=1; } }
            for(int k=0;k<7;++k) assert(seen[k]); }
          { /* the panel's other pages: statistics (1), the achievements (2-4) and Nuzlocke (5) */
            static const uint32_t vals[CTR_ACHV_VALUES]={18432,241,37,19,6,2010,3,62,44};
            z.homeStatsOn=1; z.homeStats=1; z.homeNuzOn=1; z.homeNuzCapOn=1; z.homeNuzAreas=17; z.homeNuzLost=11; z.homeNuzHere=1; z.homeNuzCap=29;
            memcpy(z.homeAchvValue,vals,sizeof(vals)); z.homeAchvMask=CtrAchv_Reached(vals);
            for(int k=0;k<6;++k) z.homeStat[k]=(unsigned)(k*1234+7);
            for(int pg=PT_PAGE_STATS; pg<=PT_PAGE_NUZLOCKE; ++pg) { char nm[32];
              if(pg==PT_PAGE_NUZLOCKE) { static const char *const names[PT_GRAVE_SHOWN]={"PIDGEY","Brocko","RATTATA","Sparky","CATERPIE","Nibbles","WEEDLE","Zubat"};
                for(int g=0;g<PT_GRAVE_SHOWN;++g){ z.homeGrave[g].level=(uint8_t)(9+g*2); snprintf(z.homeGrave[g].name,sizeof(z.homeGrave[g].name),"%s",names[g]); } }
              z.homePage=(uint8_t)pg; z.homeAchvSel=(uint8_t)(pg*3); update(&old,&z); snprintf(nm,sizeof nm,"home_page%d",pg);
              assert(CtrPokeTouch_NotebookOn(&z)==(sStyleBall!=0));
              if(sStyleBall) { int got[64]={0}; for(int y=0;y<240;++y) for(int x=0;x<320;++x) { int h=CtrPokeTouch_NotebookHit(&z,x,y); if(h>=0) got[h]=1; }
                assert(got[PT_NB_BACK]&&got[PT_NB_TAB+PT_PAGE_STATS]&&got[PT_NB_TAB+PT_PAGE_ACHV]&&got[PT_NB_TAB+PT_PAGE_NUZLOCKE]);
                for(int k=0;k<CTR_ACHV_COUNT;++k) assert(got[PT_NB_GOAL+k]==(pg>=PT_PAGE_ACHV&&pg<PT_PAGE_NUZLOCKE)); }
              if(getenv("PT_PREVIEW_DIR")) ppm(getenv("PT_PREVIEW_DIR"),nm); }
            z.homeStatsOn=0; z.homeStats=0; z.homePage=0; update(&old,&z); }
          z.homeTurbo=3; update(&old,&z);
          z.homeRepelSteps=87; z.homeRepelTotal=100; z.homeRepelKind=PT_REPEL_PLAIN; z.homeRepelHave[0]=3; update(&old,&z);
          z.homePanel=0; update(&old,&z); if(getenv("PT_PREVIEW_DIR")) ppm(getenv("PT_PREVIEW_DIR"),"home_repel");
          z.homeRepelSteps=0; update(&old,&z);
          z.homeMoney=635271; z.homeTurbo=0; update(&old,&z); h=z; }
        for(int zoom=0; zoom<HM_ZOOMS; ++zoom) {                                          /* every zoom, at a few centres: pieces move with the map */
            int centres[][2]={{384,288},{100,100},{700,500},{240,380}};
            for(unsigned c=0;c<sizeof(centres)/sizeof(centres[0]);++c) {
                int cx=centres[c][0], cy=centres[c][1];
                CtrPokeTouch_HomeClamp(zoom,&cx,&cy);
                h.mapZoom=(uint8_t)zoom; h.mapCX=(int16_t)cx; h.mapCY=(int16_t)cy; update(&old,&h);
                if(getenv("PT_PREVIEW_DIR") && c==0) { char nm[32]; snprintf(nm,sizeof(nm),"home_zoom%d",zoom); ppm(getenv("PT_PREVIEW_DIR"),nm); }
                for(unsigned i=0;i<sizeof(cells)/sizeof(cells[0]);++i) {
                    h.cursorX=(int8_t)cells[i][0]; h.cursorY=(int8_t)cells[i][1]; update(&old,&h);
                    h.playerX=(int8_t)cells[(i+2)%(sizeof(cells)/sizeof(cells[0]))][0]; h.playerY=(int8_t)cells[(i+2)%(sizeof(cells)/sizeof(cells[0]))][1]; update(&old,&h);
                    if(LabelRect(&h,&label)) { /* the name's window stays inside the map */
                        assert(label.x>=PT_HOME_X && label.y>=PT_HOME_Y && label.x+label.w<=PT_HOME_X+PT_VIEW_W && label.y+label.h<=PT_HOME_Y+PT_VIEW_H);
                    }
                }
            }
        }
        h.mapZoom=1; h.mapCX=384; h.mapCY=288; h.cursorX=3; h.cursorY=3; update(&old,&h);
        h.playerX=3; h.playerY=2; update(&old,&h);                                       /* the player under the name's window and the ring */
        strcpy(h.bar[0],"CELADON CITY, A NAME TOO LONG TO FIT ON THE MAP'S WINDOW"); update(&old,&h);
        strcpy(h.bar[0],"SAFFRON CITY"); update(&old,&h);                                 /* renamed: the old window goes, the new one comes */
        h.playerFemale=1; update(&old,&h);
        h.cursorX=h.cursorY=-1; update(&old,&h);                                         /* the destination goes: ring and window with it */
        /* The zoom buttons and the ribbon: where a touch means them, and that each paints inside its rectangle (2 px more at most). */
        {
            CtrPokeTouchRect plus=ZoomRect(1), minus=ZoomRect(0);
            assert(CtrPokeTouch_HomeZoomHit(plus.x+10,plus.y+10)==1 && CtrPokeTouch_HomeZoomHit(minus.x+10,minus.y+10)==-1);
            assert(CtrPokeTouch_HomeZoomHit(PT_HOME_X+10,PT_HOME_Y+PT_VIEW_H/2)==0 && !(plus.y+plus.h>minus.y));
            assert(plus.x+plus.w<=PT_HOME_X+PT_VIEW_W && minus.y+minus.h<=PT_HOME_Y+PT_VIEW_H);
            assert(CtrPokeTouch_HomeRibbonHit(PT_HOME_X+10,PT_HOME_Y+6) && !CtrPokeTouch_HomeRibbonHit(PT_HOME_X+100,PT_HOME_Y+60));
            for(int on=0; on<2; ++on) for(int p=0;p<2;++p) {
                CtrPokeTouchRect r=ZoomRect(p);
                sCanvas=canvas; for(int i=0;i<W*H;++i) canvas[i]=0x1357;
                ZoomButton(p,on);
                { unsigned n=0; for(int x=0;x<W;++x) for(int y=0;y<H;++y) if(at(x,y)!=0x1357) { ++n; assert(x>=r.x-2&&y>=r.y-2&&x<r.x+r.w+2&&y<r.y+r.h+2); } assert(n>100); }
            }
        }
        CtrPokeTouch_Draw(canvas,&old);                                                  /* the canvas was a marker sheet above */
        h.mapZoom=HM_ZOOMS-1; update(&old,&h); h.mapZoom=0; update(&old,&h);              /* "+" greyed at the nearest zoom, "-" at the overview */
        { int steps=0; while(!CtrPokeTouch_MapPrepare(1,0)) assert(++steps<200); }
        h.mapGroup=PT_MAP_SEVII123; h.mapReady=1; h.cursorX=4; h.cursorY=4; update(&old,&h);   /* another map: SEVII on the ribbon */
        h.mapOpen=1; update(&old,&h);                                                    /* no other map: no arrow on the ribbon */
        assert(!CtrPokeTouch_HomeRibbonHit(PT_HOME_X+10,PT_HOME_Y+6));
        h.mapOpen=3; update(&old,&h); assert(CtrPokeTouch_HomeRibbonHit(PT_HOME_X+10,PT_HOME_Y+6));
        sMap.ok=0; CtrPokeTouch_Draw(canvas,&h);                                          /* the image failed: an empty panel, so neither ribbon nor zoom answers */
        assert(!CtrPokeTouch_HomeRibbonHit(PT_HOME_X+10,PT_HOME_Y+6));
        { CtrPokeTouchRect plus=ZoomRect(1); assert(CtrPokeTouch_HomeZoomHit(plus.x+10,plus.y+10)==0); }
        sMap.ok=1; CtrPokeTouch_Draw(canvas,&h); assert(CtrPokeTouch_HomeRibbonHit(PT_HOME_X+10,PT_HOME_Y+6));
        /* A pick: the town whose orb is near the touch, else the cell it is in. */
        {
            int gx, gy, wx = 0, wy = 0, vx, vy;
            assert(CtrPokeTouch_HomeCellWorld(10,8,&wx,&wy));
            HmWorldToView(1,384,288,wx,wy,&vx,&vy);
            assert(CtrPokeTouch_HomePick(1,384,288,vx,vy,&gx,&gy) && gx==10 && gy==8);
        }
        richArt=0; iconArt=0; sPlayer.key=-1; sMap.group=-1;
    }
#endif
#ifndef PT_BASELINE
    if(!sStyleBall) {      /* the Embers pieces' spot checks: Poke Ball draws them flat */
        /* Llama (the owner's mockup, llama2_mockup.html): the shared pieces of 3ds_ember2_impl.h. Each is drawn on a canvas of a marker colour
         * and must stay inside its rectangle plus the 2 px a piece owns (the canvas redraws only what changed); the ones that do not blend
         * must draw the same twice; colours and shapes are spot-checked against the mockup's CSS. PT_PREVIEW_DIR gets a sheet of them. */
        enum { MARK = 0x1357 };
        const char *dir=getenv("PT_PREVIEW_DIR");
        #define HEX(h) UI_RGB(((h)>>16)&255,((h)>>8)&255,(h)&255)
        #define SENTINEL() do { sCanvas=canvas; for(int i=0;i<W*H;++i) canvas[i]=MARK; } while(0)
        /* Everything outside (x, y, w, h) grown by `grow` is still the marker; returns how many pixels inside it changed. */
        #define CHANGED(x,y,w,h,grow,name) llChanged(x,y,w,h,grow,name)
        struct { const EmPal *p; const char *name; unsigned g1,g2,f1,f2,lip,hl,ts; } pals[] = {
            {&kEmCream,"cream",0xffffff,0xfffdf4,0xfaf4e2,0xece2c6,0xb8a888,0xffffff,0},   /* ts of the cream is the text shadow EM_DARK_SH */
            {&kEmFlame,"flame",0xffc45a,0xff9a38,0xf8642a,0xd8301e,0x8a1610,0xffe9a8,0x7a1410},
            {&kEmBlue,"blue",0xbcdcff,0x86b8ff,0x5c9af4,0x2e68d2,0x1a46a0,0xe0f0ff,0x0e2460},
            {&kEmGold,"gold",0xfff2c0,0xffe07c,0xf8c63e,0xe0a018,0xa06c08,0xfffae0,0x603c04},
            {&kEmGreen,"green",0xccf4b8,0x94de80,0x66c660,0x2c9a48,0x1a6e2e,0xe8ffe0,0x0c4018},
            {&kEmPurple,"purple",0xe6d8ff,0xc6acff,0xa888f2,0x7a58de,0x5238a0,0xf2eaff,0x2c1c60},
            {&kEmSlate,"slate",0xaab6dc,0x8c9aca,0x7080b6,0x4c5a8c,0x2c3558,0xd0d8f0,0x20263f},
            {&kEmPartyBlue,"party blue",0xc4ecff,0x8ed4fa,0x60b8f0,0x3c92dc,0x1e5ea6,0xe8f8ff,0x184a86},
            {&kEmPartyRed,"party red",0xffd0c8,0xf8a498,0xe87c74,0xc85050,0x8a2c30,0xffe8e4,0x6a1c22},
        };
        /* The palettes are the mockup's .cr .fl .bl .go .gr .pu .sl .pb .pr, outline --o #2a2238 on every one. */
        for(unsigned i=0;i<sizeof(pals)/sizeof(pals[0]) && !sStyleBall;++i) {      /* the Embers palettes; Poke Ball swaps four of them */
            const EmPal *p=pals[i].p;
            if(pals[i].name[0]=='c' && pals[i].name[1]=='r') assert(p->inkSh==HEX(0xd0d0c8) && p->ink==HEX(0x484848));
            else assert(p->inkSh==HEX(pals[i].ts) && p->ink==EM_WHITE);
            assert(p->g1==HEX(pals[i].g1) && p->top==HEX(pals[i].g2) && p->f1==HEX(pals[i].f1) && p->bottom==HEX(pals[i].f2));
            assert(p->lip==HEX(pals[i].lip) && p->hl==HEX(pals[i].hl) && p->edge==HEX(0x2a2238));
        }
        assert(EM_DIM==HEX(0x807468) && LlPick(1,&kEmCream)==&kEmFlame && LlPick(0,&kEmCream)==&kEmCream);
        /* Pieces that must stay in their rectangle (+ the 2 px they own), and change something in it. */
        #define PIECE(x,y,w,h,grow,name,call) do { SENTINEL(); call; assert(CHANGED(x,y,w,h,grow,name)>0); } while(0)
        #define STILL(x,y,w,h,grow,name,call) do { PIECE(x,y,w,h,grow,name,call); memcpy(reference,canvas,sizeof(canvas)); call; \
            assert(!memcmp(reference,canvas,sizeof(canvas)) && name " must draw the same twice"); } while(0)
        STILL(20,20,100,60,2,"LlWindow",LlWindow(20,20,100,60));
        STILL(20,20,100,60,0,"LlWindowPlain",LlWindowPlain(20,20,100,60));
        STILL(30,40,50,1,0,"LlRule",LlRule(30,40,50));
        STILL(82,32,216,36,0,"LlHpBox",LlHpBox(82,32,216,36));
        STILL(10,10,136,9,0,"LlHpBar",LlHpBar(10,10,136,319,319));
        STILL(10,10,136,9,0,"LlHpBar half",LlHpBar(10,10,136,100,319));
        STILL(10,10,136,9,0,"LlHpBar low",LlHpBar(10,10,136,1,319));
        STILL(10,10,136,9,0,"LlHpBar empty",LlHpBar(10,10,136,0,319));
        { int w=0; PIECE(20,20,64,13,0,"LlRibbon",w=LlRibbon(20,20,"KANTO",LL_RIB_TOP,LL_RIB_BOT)); assert(w==UiTextWidth("KANTO",1)+18); }
        STILL(20,20,40,11,0,"LlRibbonBox",LlRibbonBox(20,20,40,11,7,LL_TL,LL_BLUE_TOP,LL_BLUE_BOT,"X"));
        STILL(20,20,40,11,2,"LlRibbonBox BL",LlRibbonBox(20,20,40,11,7,LL_BL,LL_RIB_TOP,LL_RIB_BOT,"1\xC2\xBA"));
        { int w=0; PIECE(20,20,80,13,0,"LlTypeBadge",w=LlTypeBadge(20,20,"TIERRA",UI_RGB(200,160,72))); assert(w==UiTextWidth("TIERRA",1)+12); }
        STILL(20,20,7,11,0,"LlCursor",LlCursor(20,20,LL_CURSOR));
        STILL(20,20,8,5,0,"LlArrow up",LlArrow(20,20,8,5,0,EM_WHITE));
        STILL(20,20,8,5,0,"LlArrow down",LlArrow(20,20,8,5,1,EM_WHITE));
        STILL(62,5,196,25,0,"LlBallTray",LlBallTray(62,5,196,25));
        STILL(150,150,24,24,0,"LlBackDisc",LlBackDisc(150,150));
        STILL(150,150,18,4,0,"LlTrayBar",LlTrayBar(150,150,18,10,100));
        STILL(150,150,15,14,0,"LlNub",LlNub(150,150,15,14,-1,0));
        STILL(150,150,15,14,0,"LlNub pressed",LlNub(150,150,15,14,1,1));
        STILL(150,150,40,14,0,"LlFlameFace",LlFlameFace(150,150,40,14,3,0));
        STILL(150,150,10,68,0,"LlScrollRail",LlScrollRail(150,150,10,68,3,28));
        { static const char *const names[3]={"OFF","LOW","HIGH"}; STILL(150,150,118,14,0,"LlSegments",LlSegments(150,150,118,14,names,3,2,1)); }
        /* HOME / OPTIONS' own pieces (3ds_poketouch.c): the mockup's switch, 30 x 15 with the knob at the right when on and at the left when off; the value box. */
        STILL(150,150,30,15,0,"LhSwitch on",LhSwitch(150,150,1));
        { uint16_t k=0, g; SENTINEL(); LhSwitch(150,150,1); g=at(150+6,150+11); k=at(150+22,150+7);
          assert(((g>>5)&63)*4>(g>>11)*8+40 && (k>>11)>26 && (k&31)>26);   /* green track on the left, the pale knob on the right */
          SENTINEL(); LhSwitch(150,150,0); g=at(150+22,150+11); k=at(150+7,150+7);
          assert(abs((int)(g>>11)*8-(int)(g&31)*8)<24 && (k>>11)>26 && (k&31)>26); }   /* grey track on the right, the knob on the left */
        STILL(150,150,30,15,0,"LhSwitch off",LhSwitch(150,150,0));
        PIECE(150,150,120,17,0,"LhValue",LhValue(150,150,120,16,"RELOJ",0));
        PIECE(150,150,120,17,0,"LhValue long",LhValue(150,150,120,16,"A VALUE FAR TOO LONG TO FIT BETWEEN THE NUBS",2));
        PIECE(150,150,150,26,0,"LhPill",LhPill(150,150,150,26,(uint16_t[26]){0}));
        STILL(150,150,30,30,1,"LlPlate",LlPlate(150,150,30,UI_RGB(64,72,104),0,0));
        PIECE(146,146,38,38,0,"LlPlate ring",LlPlate(150,150,30,UI_RGB(24,74,134),UI_RGB(232,248,255),1));   /* a px of edge, one of band, a px of edge: 3 px out */
        PIECE(146,146,50,50,0,"LlPlate ring 2",LlPlate(150,150,42,UI_RGB(138,22,16),UI_RGB(255,216,144),2));
        PIECE(150,150,9,5,0,"LlMiniText",assert(LlMiniText("PS",150,150,EM_WHITE)==9));
        /* Pieces that tint what is there (the marker colour here): inside their rectangle (+ the light row under them), no more. */
        PIECE(150,150,22,23,0,"LlLeadFrame",LlLeadFrame(150,150,22,23));
        PIECE(150,150,14,14,0,"LlTraySlot",LlTraySlot(150,150));
        PIECE(150,150,100,16,0,"LlWell",LlWell(150,150,100,15));
        PIECE(150,150,59,16,0,"LlSubPill",LlSubPill(150,150,59,15));
        /* The ring of a chosen card: round it only (nothing inside its rectangle), 2 px thick, the two colours in order, on any size. */
        {
            static const int sizes[][2]={{304,73},{150,50},{72,34},{31,39},{20,18}};
            for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i) {
                int w=sizes[i][0], h=sizes[i][1], x=6, y=6, ring=0;
                SENTINEL(); LlSelectRing(x,y,w,h);
                for(int cy=0;cy<H;++cy) for(int cx=0;cx<W;++cx) {
                    int inside=cx>=x&&cx<x+w&&cy>=y&&cy<y+h, near=cx>=x-2&&cx<x+w+2&&cy>=y-2&&cy<y+h+2;
                    /* inside the card's box the rounded corners leave a few pixels empty: the ring follows the curve there, so only the shape itself must be untouched */
                    if((inside&&Em2In(cx-x,cy-y,w,h,5))||!near) assert(at(cx,cy)==MARK);
                    else if(at(cx,cy)!=MARK) { ++ring; assert(at(cx,cy)==LL_RING_IN||at(cx,cy)==LL_RING_OUT); }
                }
                assert(ring>0);
                assert(at(x-1,y+h/2)==LL_RING_IN && at(x-2,y+h/2)==LL_RING_OUT && at(x+w,y+h/2)==LL_RING_IN && at(x+w+1,y+h/2)==LL_RING_OUT);
                assert(at(x+w/2,y-1)==LL_RING_IN && at(x+w/2,y-2)==LL_RING_OUT && at(x+w/2,y+h)==LL_RING_IN && at(x+w/2,y+h+1)==LL_RING_OUT);
                assert(at(x-1,y-1)==MARK && at(x-2,y-2)==MARK);                   /* the corners are rounded: nothing in the very corner */
                memcpy(reference,canvas,sizeof(canvas)); LlSelectRing(x,y,w,h); assert(!memcmp(reference,canvas,sizeof(canvas)));
            }
        }
        /* The shapes: the HP box's left edge leans (its top row starts 9 px in, its bottom row at 0), the ribbon's right edge leans 7 px,
         * the tray's two ends lean 9 px; the outline is the slate, the bar's fill widths follow the HP. */
        SENTINEL(); LlHpBox(40,40,216,36);
        assert(at(40+8,40)==MARK && at(40+9,40)==LL_SLATE && at(40,40+35)==LL_SLATE && at(40+215,40)==LL_SLATE && at(40+215,40+35)==LL_SLATE);
        assert(at(40,40)==MARK && at(40+4,40+18)!=MARK && at(40+9,40+18)!=LL_SLATE && at(40+108,40+18)!=MARK && at(40+108,40+18)!=LL_SLATE);
        SENTINEL(); LlRibbon(40,40,"STAB",LL_RIB_TOP,LL_RIB_BOT);
        { int w=UiTextWidth("STAB",1)+18; assert(at(40+w-1,40)!=MARK && at(40+w-1,40+12)==MARK && at(40+w-8,40+12)!=MARK && at(40+w-7,40+12)==MARK && at(40,40)!=MARK && at(40,40+12)!=MARK); }
        SENTINEL(); LlRibbonBox(40,40,40,11,7,LL_TL|LL_BL,LL_RIB_TOP,LL_RIB_BOT,"");
        assert(at(40,40)==MARK && at(40,40+10)==MARK && at(40+4,40)!=MARK && at(40,40+5)!=MARK);   /* the rounded corners are cut */
        SENTINEL(); LlBallTray(62,5,196,25);
        assert(at(62+9,5)==LL_SLATE_DK && at(62+8,5)==MARK && at(62,5+24)==LL_SLATE_DK && at(62+195,5)==LL_SLATE_DK && at(62+195-9,5+24)==LL_SLATE_DK && at(62+195-8,5+24)==MARK);
        assert(at(62+98,5+12)!=MARK && at(62+98,5+12)!=LL_SLATE_DK);
        /* The window: outline, white, two px of sky blue, a px of light blue, then the paper. */
        SENTINEL(); LlWindow(20,20,100,60);
        assert(at(20+50,20)==LL_SLATE && at(20+50,21)==EM_WHITE && at(20+50,22)==HEX(0x7ab4d8) && at(20+50,23)==HEX(0x7ab4d8) && at(20+50,24)==HEX(0xc8e4f0));
        assert(at(20,20+30)==LL_SLATE && at(21,20+30)==EM_WHITE && at(22,20+30)==HEX(0x7ab4d8) && at(24,20+30)==HEX(0xc8e4f0) && at(20+50,25)==EM_WHITE);
        assert(at(20+50,20+60+0)!=MARK && at(20+50,20+60+1)!=MARK && at(20+50,20+60+2)==MARK);         /* its shadow: two rows */
        /* The HP bar: the fill's width follows the HP (green over half, yellow over a fifth, red below) and is clipped by the track's ends. */
        {
            int tx=10+15, ty=12, tw=136-17;
            SENTINEL(); LlHpBar(10,10,136,319,319);
            assert(at(tx+5,ty+3)==HEX(0x30c848) && at(tx+5,ty)==HEX(0xa8f8b8) && at(tx+tw-1,ty+4)==LL_SLATE && at(tx+tw-1,ty+3)==HEX(0x30c848) && at(tx,ty)==LL_SLATE);
            SENTINEL(); LlHpBar(10,10,136,100,319);                         /* 31 percent: yellow, 37 px of a 119 px track */
            assert(at(tx+36,ty+3)==HEX(0xe8b820) && at(tx+37,ty+3)==HEX(0x586080) && at(tx+5,ty)==HEX(0xf8e890));
            SENTINEL(); LlHpBar(10,10,136,1,319);                           /* a sliver is one pixel, red */
            assert(at(tx,ty+3)==HEX(0xe03828) && at(tx+1,ty+3)==HEX(0x586080));
            SENTINEL(); LlHpBar(10,10,136,0,319);
            assert(at(tx,ty+3)==HEX(0x586080) && at(tx+5,ty+3)==HEX(0x586080));
            assert(at(10+3,10+2)==HEX(0xf8b020) || at(10+4,10+2)==HEX(0xf8b020));   /* the orange label */
        }
        /* Text that does not fit ends in "..." (Em2Fit): the ribbon never paints past its slant. */
        SENTINEL(); LlRibbonBox(40,40,30,13,7,0,LL_RIB_TOP,LL_RIB_BOT,"A VERY LONG RIBBON");
        for(int cy=0;cy<H;++cy) for(int cx=70;cx<W;++cx) assert(at(cx,cy)==MARK);
        /* The cursor: red, with the shadow one px right and below; white on a chosen row. */
        SENTINEL(); LlCursor(40,40,EM_WHITE);
        assert(at(40,45)==EM_WHITE && at(40,41)==EM_WHITE && at(40,50)==LL_CURSOR_SH && at(46,45)==LL_CURSOR_SH);
#ifndef PT_OLDSRC
        {
            /* The faster drawing of the shapes (a column at a time, kept colours) draws what the plain per-pixel / per-row code of before did,
             * on the screen and over its edges. */
            static const uint8_t cut[6][4]={{0},{1},{1},{2,1},{3,2,1},{4,2,1,1}};
            static uint16_t mine[W*H];
            const int pos[][2]={{20,20},{-7,-5},{300,215},{-30,100},{310,-20}};
            for(int d=1;d<=70;++d) for(unsigned k=0;k<5;++k) {
                int x=pos[k][0], y=pos[k][1];
                SENTINEL(); Em2Disc(x,y,d,0x2222); memcpy(mine,canvas,sizeof(mine));
                SENTINEL();
                for(int row=0;row<d;++row) { int dy=2*row+1-d,left=d; for(int col=0;col<d;++col) { int dx=2*col+1-d; if(dx*dx+dy*dy<=d*d) { left=col; break; } }
                    if(left<d) Fill(x+left,y+row,d-2*left,1,0x2222); }
                assert(!memcmp(mine,canvas,sizeof(mine)) && "Em2Disc as the per-row disc");
                if(d<14 || d%9) continue;
                SENTINEL(); LlPlate(x,y,d,0x1111,0,0); memcpy(mine,canvas,sizeof(mine));
                SENTINEL(); Em2Disc(x-1,y-1,d+2,0x1111);
                for(int row=0;row<d;++row) for(int col=0;col<d;++col) { uint16_t c; if(LlPlateColour(d,col,row,&c)) Px(x+col,y+row,c); }
                assert(!memcmp(mine,canvas,sizeof(mine)) && "LlPlate as the per-pixel plate");
            }
            for(int w=14;w<=60;w+=(w<24?1:7)) for(int h=14;h<=60;h+=(h<24?1:7)) for(unsigned k=0;k<5;++k) {
                int x=pos[k][0], y=pos[k][1];
                SENTINEL(); LlWindowPlain(x,y,w,h); memcpy(mine,canvas,sizeof(mine));
                SENTINEL();
                UiRoundFill(x,y,w,h,5,LL_SLATE); UiRoundFill(x+1,y+1,w-2,h-2,5,EM_WHITE); UiRoundFill(x+2,y+2,w-4,h-4,4,UI_RGB(122,180,216));
                UiRoundFill(x+4,y+4,w-8,h-8,3,UI_RGB(200,228,240)); LlGrad(x+5,y+5,w-10,h-10,2,EM_WHITE,UI_RGB(248,248,240));
                assert(!memcmp(mine,canvas,sizeof(mine)) && "LlWindowPlain as its five fills of before");
            }
            for(int w=3;w<=64;w+=(w<20?1:9)) for(int h=3;h<=64;h+=(h<20?1:9)) for(unsigned k=0;k<5;++k) {
                int x=pos[k][0], y=pos[k][1];
                SENTINEL(); EmButton(x,y,w,h+3,&kEmGold,3,0); memcpy(mine,canvas,sizeof(mine));      /* the lip, the outline and the face in one go */
                SENTINEL();
                { int face=h, fy=y; UiRoundFill(x,y+3,w,face,5,kEmGold.edge); UiRoundFill(x+1,y+4,w-2,face-2,4,kEmGold.lip);
                  UiRoundFill(x,fy,w,face,5,kEmGold.edge); Em2Face(x+1,fy+1,w-2,face-2,4,kEmGold.g1,kEmGold.top,kEmGold.f1,kEmGold.bottom);
                  Fill(x+5,fy+1,w-10,1,kEmGold.hl); }
                assert(!memcmp(mine,canvas,sizeof(mine)) && "EmButton as its fills of before");
                if(w<12||h<14) continue;
                SENTINEL(); Em2Note(x,y,w,h); memcpy(mine,canvas,sizeof(mine));
                SENTINEL();
                UiRoundFill(x,y,w,h,5,EM2_SLATE); Em2Fill3(x+1,y+1,w-2,h-2,4,UI_RGB(255,253,248),UI_RGB(251,245,234),(h-2)*55/100,UI_RGB(242,232,214));
                Fill(x+4,y+1,w-8,1,EM_WHITE); Fill(x+3,y+h-3,w-6,2,UI_RGB(232,220,198));
                UiRoundFill(x+4,y+6,4,h-12,2,EM2_STRIPE_TOP); Em2Fill3(x+4,y+6,4,h-12,2,EM2_STRIPE_TOP,EM2_STRIPE_BOT,(h-12)/2,EM2_STRIPE_BOT);
                Fill(x+8,y+7,1,h-14,EM_WHITE);
                assert(!memcmp(mine,canvas,sizeof(mine)) && "Em2Note as its fills of before");
            }
            for(int radius=0;radius<=5;++radius) for(int w=1;w<=24;w+=(w<14?1:5)) for(int h=1;h<=24;h+=(h<14?1:5)) for(unsigned k=0;k<5;++k) {
                int x=pos[k][0], y=pos[k][1], r=radius>h/2?h/2:radius, rows;
                if(r*2>w) r=w/2;
                SENTINEL(); UiRoundFill(x,y,w,h,radius,0x3333); memcpy(mine,canvas,sizeof(mine));
                SENTINEL();
                for(rows=0;rows<4&&cut[r][rows];++rows) { int c=cut[r][rows]; Fill(x+c,y+rows,w-2*c,1,0x3333); Fill(x+c,y+h-1-rows,w-2*c,1,0x3333); }
                Fill(x,y+rows,w,h-2*rows,0x3333);
                assert(!memcmp(mine,canvas,sizeof(mine)) && "UiRoundFill as the rows of before");
                for(int s0=0;s0<h;s0+=3) for(int s1=s0+1;s1<=h+1;s1+=4) {      /* the same with rows s0..s1 left out */
                    SENTINEL(); UiRoundFillSkip(x,y,w,h,radius,0x3333,s0,s1); memcpy(mine,canvas,sizeof(mine));
                    SENTINEL(); UiRoundFill(x,y,w,h,radius,0x3333);
                    for(int row=s0;row<s1&&row<h;++row) for(int cx=x;cx<x+w;++cx) if((unsigned)cx<W&&(unsigned)(y+row)<H) canvas[cx*H+H-1-(y+row)]=MARK;
                    assert(!memcmp(mine,canvas,sizeof(mine)) && "UiRoundFillSkip leaves its rows alone");
                }
            }
        }
#endif
        if(getenv("PT_BENCH")) {
            /* PT_BENCH=n: what each Llama piece costs to draw (microseconds, n draws each), for comparing a change of how they draw. */
            int n=atoi(getenv("PT_BENCH")); struct timespec a,b; double us;
            #define BENCH(name,call) do { SENTINEL(); clock_gettime(CLOCK_MONOTONIC,&a); for(int i_=0;i_<n;++i_) { call; } clock_gettime(CLOCK_MONOTONIC,&b); \
                us=((b.tv_sec-a.tv_sec)*1e9+(b.tv_nsec-a.tv_nsec))/1e3/n; fprintf(stderr,"BENCH %-22s %8.2f\n",name,us); } while(0)
            BENCH("LlWindow 228x80",LlWindow(7,153,228,80));
            BENCH("LlHpBox 216x36",LlHpBox(82,32,216,36));
            BENCH("LlHpBar 136",LlHpBar(10,10,136,100,319));
            BENCH("LlRibbon",LlRibbon(20,20,"KANTO",LL_RIB_TOP,LL_RIB_BOT));
            BENCH("LlTypeBadge",LlTypeBadge(20,20,"TIERRA",UI_RGB(200,160,72)));
            BENCH("EmButton cream 150x53",EmButton(8,36,150,53,&kEmCream,3,0));
            BENCH("EmButton flame 304x75",EmButton(8,36,304,75,&kEmFlame,3,0));
            BENCH("EmButton pressed",EmButton(8,36,150,53,&kEmCream,3,1));
            BENCH("LlPlate 63 ring2",LlPlate(18,41,63,kEmFlame.lip,UI_RGB(255,216,144),2));
            BENCH("LlPlate 38 ring1",LlPlate(18,41,38,kEmFlame.lip,EM_WHITE,1));
            BENCH("LlPlate 19",LlPlate(7,34,19,EM2_SLATE,0,0));
            BENCH("LlBackDisc",LlBackDisc(240+24,154+14-1));
            BENCH("Em2CardShadow",Em2CardShadow(8,36,150,50));
            BENCH("EmIcon",EmIcon(0,10,10,1));
            BENCH("LlWell",LlWell(20,20,80,20));
            BENCH("Em2Note 240x64",Em2Note(4,172,240,64));
            BENCH("LlSelectRing",LlSelectRing(8,36,150,53));
            BENCH("LlBallTray",LlBallTray(62,5,196,25));
            BENCH("UiRoundFill 150x50",UiRoundFill(8,36,150,50,5,0x1234));
            BENCH("TsBackdrop",TsBackdrop());
            BENCH("Text TERREMOTO",Em2Text("TERREMOTO",20,20,EM_DARK,EM_DARK_SH,120));
            BENCH("Text long (cut)",Em2Text("UN TERREMOTO QUE GOLPEA A TODOS",20,20,EM_DARK,EM_DARK_SH,120));
            #undef BENCH
        }
        if(dir) {
            /* A sheet of the pieces, laid out as the mockup lays them (panels 1, 2 and 4), for a look next to the mockup's pictures. */
            static const char *const types[]={"TIERRA","FUEGO","DRAGON","NORMAL"};
            const uint16_t tcol[4]={UI_RGB(200,160,72),UI_RGB(240,128,48),UI_RGB(112,56,248),UI_RGB(168,168,120)};
            memset(sPtFontReady,0,sizeof(sPtFontReady));
            sCanvas=canvas; TsBackdrop();
            /* panel 1: the tray, the FIGHT card, four action cards */
            LlBallTray(62,5,196,25);
            LlLeadFrame(62+13,5+1,22,23);
            for(int i=0;i<5;++i) { LlTrayBar(62+15+28*i,5+18,18,i==3?0:i==2?44:i==1?82:100,100); if(i==4) LlTraySlot(62+157,5+5); }
            EmButton(8,36,304,73+2,&kEmFlame,3,0); LlSelectRing(8,36,304,75);
            LlPlate(8+9+1,36+4+1,63,kEmFlame.lip,UI_RGB(255,216,144),2);
            UiText("LUCHAR",8+88,36+7,EM_WHITE,kEmFlame.inkSh,1,300);
            LlTypeBadge(8+170,36+8,"TIERRA",UI_RGB(200,160,72));
            LlHpBox(8+82,36+32,216,36);
            UiText("Groudon",8+82+16,36+32+4,EM_DARK,EM_DARK_SH,1,300);
            UiText("Nv100",8+82+164,36+32+4,EM_DARK,EM_DARK_SH,1,300);
            LlHpBar(8+82+13,36+32+20,136,319,319);
            UiText("319/319",8+82+156,36+32+18,EM_DARK,EM_DARK_SH,1,300);
            { const EmPal *ps[4]={&kEmBlue,&kEmGold,&kEmGreen,&kEmPurple}; const char *nm[4]={"MOCHILA","POKE BALL","POKEMON","HUIR"};
              for(int i=0;i<4;++i) { int x=8+77*i; EmButton(x,120,73,108,ps[i],3,0); EmLabel(nm[i],x,73,120+61-3+3,9,ps[i]); LlSubPill(x+7,120+85,59,15); UiText("OBJETOS",x+13,120+88,EM_WHITE,ps[i]->inkSh,1,x+66); } }
            ppm(dir,"llama_battle");
            TsBackdrop();
            /* panel 2: the tray, four move cards (the first chosen), a window with a rule and a ribbon, CANCEL with the back disc */
            LlBallTray(62,5,196,25); LlLeadFrame(62+13,5+1,22,23);
            for(int i=0;i<4;++i) {
                int x=i%2?162:8, y=i<2?36:93;
                EmButton(x,y,150,50+3,&kEmCream,3,0);
                if(i==0) LlSelectRing(x,y,150,53);
                UiRoundFill(x+1,y+1,6,49,5,tcol[i]);
                UiText(i==0?"TERREMOTO":i==1?"LANZALLAMAS":i==2?"GARRA DRAGON":"DANZA ESPADA",x+(i==0?21:13),y+5,EM_DARK,EM_DARK_SH,1,x+110);
                if(i==0) LlCursor(x+11,y+6,LL_CURSOR);
                LlTypeBadge(x+150-6-UiTextWidth(types[i],1)-12,y+5,types[i],tcol[i]);
                UiText("POT 100  PRE 100",x+13,y+20,EM_DIM,EM_DARK_SH,1,x+140);
            }
            LlWindow(7,153,228,80);
            UiText("TERREMOTO",8+12,154+9,EM_DARK,EM_DARK_SH,1,200);
            LlRibbon(8+160,154+8,"STAB",LL_RIB_TOP,LL_RIB_BOT);
            LlRule(8+12,154+25,202);
            UiText("Un terremoto que golpea a",8+12,154+31,EM_DIM,EM_DARK_SH,1,230);
            EmButton(240,154,72,75+3,&kEmSlate,3,0); LlBackDisc(240+24,154+14-1);
            EmLabel("CANCELAR",240,72,154+46,9,&kEmSlate);
            ppm(dir,"llama_moves");
            TsBackdrop();
            /* panel 4: the party's six cards (blue, the last fainted, one empty), the note and CANCEL */
            for(int i=0;i<6;++i) {
                int x=i%2?162:8, y=6+53*(i/2), dead=i==3;
                const EmPal *p=dead?&kEmPartyRed:&kEmPartyBlue;
                if(i==5) { UiRoundFill(x,y,150,51,5,UI_RGB(34,6,6)); continue; }
                EmButton(x,y,150,48+3,p,3,0);
                if(i==0) LlSelectRing(x,y,150,51);
                LlPlate(x+5+1,y+4+1,38,p->inkSh,EM_WHITE,1);
                UiText(i==0?"GROUDON":i==1?"CHARIZARD":i==2?"PIKACHU":"ONIX",x+52,y+4,EM_WHITE,p->inkSh,1,x+100);
                LlHpBar(x+52,y+19,92,dead?0:i==2?31:100,i==2?70:100);
                if(i==0) LlRibbonBox(x+1,y+37,UiTextWidth("1\xC2\xBA",1)+18,11,7,LL_BL,LL_RIB_TOP,LL_RIB_BOT,"1\xC2\xBA");
                if(i==2) LlTypeBadge(x+52,y+31,"PAR",UI_RGB(216,168,24));
            }
            LlWindow(7,169,228,65);
            UiText("Elige un POKEMON.",8+12,170+9,EM_DARK,EM_DARK_SH,1,220);
            LlRule(8+12,170+25,202);
            EmButton(240,170,72,60+3,&kEmSlate,3,0); LlBackDisc(240+24,170+8-1);
            EmLabel("CANCELAR",240,72,170+36,9,&kEmSlate);
            ppm(dir,"llama_party");
        }
        #undef PIECE
        #undef STILL
        #undef SENTINEL
        #undef CHANGED
        #undef HEX
    }
#endif
    if(viewports) fclose(viewports);
    if(realPack) fclose(realPack);
    free(realIndex);
    /* The game's own picture in HOME's layout (the Pokedex's habitat map): into it, a note that changes, and out of it. */
    v.viewport=1; v.pictureHome=1; update(&old,&v); strcpy(v.bar[0],"Pokedex"); strcpy(v.bar[1],"Back goes a step."); update(&old,&v);
    v.pictureHome=0; v.viewport=0; update(&old,&v);
    /* Poke Ball OPTIONS: its hit zones (rows 22 apart in the card from (82, 10), the value in the right half, a tab a page at the left, the button). */
    if (getenv("PT_STYLE")) {
        int row = -1, zone = -1;

        sBallFull = 1; sBallExitR = sBfExit;
        assert(CtrPokeTouch_OptionHit(90, 20, 7, &row, &zone) && row == 0 && zone == PT_OPT_ZONE_LABEL);
        assert(CtrPokeTouch_OptionHit(200, 85, 7, &row, &zone) && row == 3 && zone == PT_OPT_ZONE_PREV);
        assert(CtrPokeTouch_OptionHit(300, 85, 7, &row, &zone) && row == 3 && zone == PT_OPT_ZONE_NEXT);
        assert(!CtrPokeTouch_OptionHit(40, 20, 7, &row, &zone) && !CtrPokeTouch_OptionHit(90, 31, 7, &row, &zone) && !CtrPokeTouch_OptionHit(90, 20, 0, &row, &zone));
        assert(CtrPokeTouch_OptionSegment(200, 3) == 0 && CtrPokeTouch_OptionSegment(250, 3) == 1 && CtrPokeTouch_OptionSegment(300, 3) == 2);
        assert(CtrPokeTouch_HitOptPage(40, 20) && !CtrPokeTouch_HitOptPage(100, 40) && CtrPokeTouch_HitBack(286, 192) && !CtrPokeTouch_HitBack(100, 10));
        /* The tabs: 20 px a page while eight fit, closer with more; nothing under the last one. */
        assert(CtrPokeTouch_OptPageDot(40, 10, 7) == 0 && CtrPokeTouch_OptPageDot(40, 27, 7) == 1 && CtrPokeTouch_OptPageDot(40, 130, 7) == 6);
        assert(CtrPokeTouch_OptPageDot(40, 150, 7) == -1 && CtrPokeTouch_OptPageDot(100, 20, 7) == -1 && CtrPokeTouch_OptPageDot(40, 2, 7) == -1);
        for (int pages = 1; pages <= PT_OPT_TABS; ++pages)
            for (int tab = 0; tab < pages; ++tab)
                assert(CtrPokeTouch_OptPageDot(40, BO_CARD_Y + tab * BallOptTabStep(pages) + 5, pages) == tab && BO_CARD_Y + (tab + 1) * BallOptTabStep(pages) <= BO_CARD_Y + BO_CARD_H + 1);
        sBallFull = 0;
        assert(CtrPokeTouch_OptPageDot(230,15,7)==-1);                              /* the classic header has the one PAGE button */
    }
    /* The change of screen: closed in the middle (red, the band, white), the new picture exactly at the end, nothing outside its buffer. */
    if (getenv("PT_STYLE")) {
        static uint16_t from[W * H], to[W * H], out[W * H + 2];
        const int steps = CtrPokeTouch_ShutterSteps();

        assert(steps > 0 && steps <= 24);                                           /* 0.4 s at most */
        for (int i = 0; i < W * H; ++i) {
            from[i] = 0x1111;
            to[i] = 0x2222;
        }
        for (int button = 0; button < 4; ++button) {
            out[0] = out[W * H + 1] = 0xabcd;
            for (int n = 0; n < steps; ++n) {
                CtrPokeTouch_Shutter(out + 1, from, to, n, button & 1, button >> 1);
                for (int i = 0; i < W * H; ++i)
                    assert(out[1 + i] != (n < steps / 2 ? 0x2222 : 0x1111));       /* never the two pictures together */
            }
            assert(out[0] == 0xabcd && out[W * H + 1] == 0xabcd && !memcmp(out + 1, to, sizeof(to)));
            CtrPokeTouch_Shutter(out + 1, from, to, steps / 2, button & 1, button >> 1);
            for (int i = 0; i < W * H; ++i)
                assert(out[1 + i] != 0x1111 && out[1 + i] != 0x2222);
            assert(out[1 + 10 * H + H - 1 - (BO_BAND_Y + 2)] == BL_BAND && out[1 + 10 * H + 5] == BL_WHITE);
        }
        memset(&v, 0, sizeof(v));
        assert(CtrPokeTouch_ScreenKind(&v) == PT_KIND_NONE);
        v.home = 1; assert(CtrPokeTouch_ScreenKind(&v) == PT_KIND_HOME);
        v.options = 1; assert(CtrPokeTouch_ScreenKind(&v) == PT_KIND_OPTIONS);
        v.viewport = 1; assert(CtrPokeTouch_ScreenKind(&v) == PT_KIND_NONE);        /* the game's own picture is the GPU's */
        v.viewport = v.options = 0; v.choice.on = 1; assert(CtrPokeTouch_ScreenKind(&v) == PT_KIND_NONE);
    }
    /* The Poke Ball style swaps the shared palettes and swaps them back exactly. */
    if (!getenv("PT_STYLE")) {
        EmPal flame = kEmFlame, cream = kEmCream, grey = kEmGrey, slate = kEmSlate;

        CtrPokeTouch_SetStyle(1);
        assert(CtrPokeTouch_Style() == 1 && kEmFlame.ink != flame.ink && kEmCream.ink == EM_WHITE && kEmSlate.edge != slate.edge && kEmGrey.top != grey.top);
        CtrPokeTouch_SetStyle(1);
        CtrPokeTouch_SetStyle(0);
        assert(CtrPokeTouch_Style() == 0 && !memcmp(&kEmFlame, &flame, sizeof(flame)) && !memcmp(&kEmCream, &cream, sizeof(cream))
               && !memcmp(&kEmGrey, &grey, sizeof(grey)) && !memcmp(&kEmSlate, &slate, sizeof(slate)));
    }
    puts("PASS real renderer: decoder, 4bpp, geometry, viewport, incremental states, X/Y/RUN, save/back hit-tests");
    return 0;
}
