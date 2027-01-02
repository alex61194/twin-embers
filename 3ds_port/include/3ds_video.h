#ifndef CTR_VIDEO_H
#define CTR_VIDEO_H
#include <stdbool.h>
#include <stdint.h>

#define CTR_GAME_WIDTH 400
#define CTR_GAME_HEIGHT 240

/*
 * A GBA stage keeps the native pixel grid: the 240x160 picture sits 1:1 in the
 * middle of the 400x240 screen, and the compositor fills the space around it
 * from the picture's own art (see DrawStageBg in 3ds_video.c).
 */
#define CTR_STAGE_X ((CTR_GAME_WIDTH - 240) / 2)
#define CTR_STAGE_Y ((CTR_GAME_HEIGHT - 160) / 2)
/* The battle scene: centred across, resting on the bottom edge. */
#define CTR_BATTLE_X CTR_STAGE_X
#define CTR_BATTLE_Y (CTR_GAME_HEIGHT - 160)
/*
 * The battle scene is zoomed 1.5 and composed straight onto the 400x240
 * surface with nearest sampling: the middle of its bottom edge (GBA 120,112)
 * sits on screen (200,192), on top of the 1:1 text box, at whole-pixel
 * offsets (20, 24). Every GBA pixel is one or two screen pixels, never a blend
 * of two (the old 1.4 went through a bilinear resample and read as blurry).
 * HeartGold's pictures are drawn 1:1 on the screen over it (CTR_GEN4_SCALE).
 */
#define CTR_BATTLE_ZOOM 1.5f
/* A move's background over a native battle picture is stretched from the scene's 360x168 to the 400x192 above the text box
 * (about the scene's bottom centre, GBA 120,112). */
#define CTR_MOVE_BG_SX (400.0f / 360.0f)
#define CTR_MOVE_BG_SY (192.0f / 168.0f)

typedef struct
{
    const uint8_t *vram;
    const uint16_t *palette;
    const uint16_t *oam;
    const uint16_t *regs;
} CtrVideoMemory;

typedef struct
{
    uint32_t frames, tiles, uploads, sprites, errors, stereo, planes;
    uint16_t display;
    float fps, cpuMs, gpuMs, waitMs, commandUsage;
} CtrVideoStats;

bool CtrVideo_Init(void);
void CtrVideo_Shutdown(void);
void CtrVideo_Bind(CtrVideoMemory memory);
void CtrVideo_Present(void);
/* Read-only snapshot of the exact shadow inputs and requested compositor view. */
void CtrVideo_DumpState(void);
/* Keep showing the last top-screen frame instead of the game's screen. */
void CtrVideo_HoldTop(bool hold);
/* The FPS counter (top-right corner of the top screen): shown by default; off, it is not drawn at all. */
void CtrVideo_SetFpsCounter(bool on);
/* The build's version (e.g. "v0.2.1"), shown in the title screen's footer; empty, nothing is shown. */
void CtrVideo_SetBuildLabel(const char *label);
/* The field's barn-door wipe encodes its horizontal bounds in GBA window units. */
void CtrVideo_SetFieldBarnDoorWipe(bool active);
/* Field-move Pokemon and streak strip share the native screen centre. */
void CtrVideo_SetFieldMoveShowMon(bool active);
/* Cave darkness: the complete normalized WIN0H scanline circle, or NULL to release. */
void CtrVideo_SetFlashWindow(const uint16_t *bounds, unsigned count);
/* The bottom screen keeps what it last showed (a route between two PokeTouch
 * screens: no HOME, black or unwinding GBA screen in between). */
void CtrVideo_HoldBottom(bool hold);
/* Fast-forward speed (1 = off), shown as >>N in the top screen's corner. */
void CtrVideo_SetFastForward(unsigned speed);
/* The low battery's sign, blinking in the top-left corner of the upper screen (3ds_power.h). */
void CtrVideo_SetBatteryLow(bool low);
/* 3D DEPTH: 0 the game stays flat with the slider up, 1 normal, 2 the layers come out twice as far. Taken at the next frame. */
void CtrVideo_SetStereoDepth(int level);
/* The system tick at which the last shown frame began, just after the refresh it waited for. */
uint64_t CtrVideo_FrameStartTick(void);
/*
 * The bottom screen presented by the GPU: every frame draws the bottom canvas
 * and, over its viewport (3ds_poketouch.h), the GBA picture sampled straight
 * from the composed logical surface at 0.85; with TOP held only that surface
 * is composed. Off: the CPU path (CtrBottom_BlitRect). Returns whether it is on
 * (false when the bottom target could not be made).
 */
bool CtrVideo_SetBottomViewport(bool on);
/* Only the PC field menu uses the lower-aligned GBA BG0 window as source. */
void CtrVideo_SetBottomViewportPcField(bool on);
void CtrVideo_SetBottomViewportOrigin(int x, int y);   /* where the GBA picture is put on the lower screen */
/* The rectangle [x0, x1) x [y0, y1) of the bottom canvas changed (screen
 * coordinates, y down); only it is read, at the next Present. */
void CtrVideo_BottomCanvasRect(const uint16_t *canvas, int x0, int y0, int x1, int y1);
/* The bottom canvas upload since the last call: texels written and the ticks
 * it took (both reset). Opt-in profiling of the bottom subsystem. */
void CtrVideo_BottomUploadStats(uint32_t *pixels, uint64_t *ticks);
/* Frees the 2D compositor's 3D depth planes before the next frame, for the
 * overworld when it cannot place an atlas. */
void CtrVideo_RequestPlaneRelease(void);
/*
 * Whether the frames that follow are a GBA stage: a screen composed as one
 * 240x160 picture (credits, Oak speech), shown 1:1 in the middle of the top
 * screen with the space around it filled from its own art. See docs/ARCHITECTURE.md.
 */
void CtrVideo_SetStage(bool stage);
/* Keep foreground text strictly inside 240x160 for the Oak/tutorial stage. */
void CtrVideo_SetStageUi(bool active);
/* Boot/intro/title: authored coordinates composed onto the native TOP canvas. */
void CtrVideo_SetIntro(bool intro);
/* Scenery tiles cover the native canvas; other layers retain their own pixel grid. */
void CtrVideo_SetIntroBackgrounds(unsigned mask, unsigned repeat, unsigned top, unsigned bottom);
/* Foreground intro backgrounds (a mask of BG numbers) whose last tile column goes on to the canvas's right edge. */
void CtrVideo_SetIntroEdgeFill(unsigned mask);
/* Strict centred GBA clipping for authored transitions (false in the field). */
void CtrVideo_SetNativeViewport(bool native);
/* FireRed's battle transition is running: the field stays the 400x240 canvas under its effect (it is not the strict 240x160 viewport). */
void CtrVideo_SetBattleTransition(bool active);
void CtrVideo_SetTransitionBg0Canvas(unsigned mode);
/* Called from FireRed's code (battle_transition.c, battle_anim.c). */
void CtrPokeballTrail_Reset(void);
unsigned CtrPokeballTrail_Count(void);
void CtrPokeballTrail_Ball(unsigned i, unsigned side, uint32_t *args);
void CtrPokeballTrail_Mark(int x, int y);
int CtrPokeballTrail_Right(void);
void CtrVideo_SetMoveBackground(const void *tilemap);
/*
 * Whether the frames that follow are a GBA screen shown centred (the fly map, the Town Map):
 * 1:1 at the stage position, with only the layers that wrap on the GBA and
 * sprites reaching into the margins.
 */
void CtrVideo_SetCentred(bool centred);
/* Full 400x240 interface with ordinary BG composition and no field UI shift. */
void CtrVideo_SetNativeUi(bool nativeUi);
/* While the quest log's playback windows exist: its top bar on the canvas top,
 * its description and bottom bar on the canvas bottom, both full width. */
void CtrVideo_SetQuestLogLayout(bool layout);
void CtrVideo_SetMapNamePopup(bool active);
/* While FireRed's forest map preview fades into the field: its picture covers the canvas. */
void CtrVideo_SetForestPreview(bool active);
/* Whether the field being shown is outdoors with the day/night option on: the
 * compositor then tints the map and its sprites by the hour (3ds_day_night.h),
 * and lights the windows its tilesets list (3ds_day_night_lights.h; either list
 * may be NULL). Menus and text boxes keep their colours. second is the second
 * of the day the player chose in OPTIONS, or negative for the 3DS clock's. */
void CtrVideo_SetDayNight(bool outdoors, int second, const uint16_t *primary, unsigned primaryCount,
                          const uint16_t *secondary, unsigned secondaryCount);
/* Where the field's tilemap stands on the map, for the windows' own hours:
 * the BG cell (tileX, tileY) holds the top-left tile of map metatile (mapX,
 * mapY), the cells left of it reach viewLeft (negative), and map tells one
 * map from another. Not valid: every listed window is lit. */
void CtrVideo_SetDayNightCamera(bool valid, int tileX, int tileY, int viewLeft, int mapX, int mapY, unsigned map);
/* The street lamps near the screen (3ds_street_lamps.h), told again every frame: the GBA screen position of the
 * top left corner of each one's metatile, which may be a frame old. beacon: one the map already has, given only its
 * light. Drawn only with the day/night option on. */
void CtrVideo_ClearStreetLamps(void);
void CtrVideo_AddStreetLamp(int x, int y, bool beacon);
/* The field's tile on BG1-3 at a place on the map, in tiles, or 0xffff (the night windows walk their glass on it). */
void CtrVideo_SetDayNightMapTile(uint16_t (*tile)(unsigned bg, int x, int y));
/* In battle, the HeartGold picture an OAM entry stands for (3ds_battle_gen4.c), drawn in its place. NULL: none. */
struct CtrGen4Obj;
void CtrVideo_SetObjOverride(bool (*match)(unsigned attr2, struct CtrGen4Obj *out));
/* The 16 colours (BGR555, colour 0 unused) of a field NPC picture slot (CtrNpc_Match). */
void CtrVideo_SetNpcPalette(unsigned slot, const uint16_t *colours);
/* In battle, the port's own healthboxes (3ds_battle_hud.c): which OAM tiles are a healthbox's, and its picture. */
struct CtrHudImage;
void CtrVideo_SetBattleHud(unsigned (*match)(unsigned tile, unsigned *battler),
                           const struct CtrHudImage *(*image)(unsigned battler));
/* Leaves a BG0 rectangle (tiles) out of the upper screen: a field menu the lower screen draws. w 0 for none. */
void CtrVideo_HideBg0Rect(int x, int y, int w, int h);
/*
 * Whether the frames that follow are the battle scene: the 240x160 picture 1:1
 * at (CTR_BATTLE_X, CTR_BATTLE_Y), so that its text box lies on the bottom
 * edge of the top screen, the text box stretched to the full width and the
 * scene above and beside it carried on from its own layers. See docs/ARCHITECTURE.md.
 */
void CtrVideo_SetBattle(bool battle);
/*
 * Per-scanline values of background scroll registers for the next frame: reg
 * is the offset from BG0HOFS, wide means two registers per line (32-bit DMA),
 * values holds one unit per line. NULL values turns it off.
 */
void CtrVideo_SetLineScroll(unsigned reg, bool wide, const void *values, unsigned lines);
/* Per-scanline BLDY values produced by the title's HBlank DMA. NULL disables. */
void CtrVideo_SetLineBrightness(const uint16_t *values, unsigned lines);
/* A battle transition's bend of the field, a value per GBA line (160): 1 across, 2 up and down, 0 none. */
void CtrVideo_SetFieldLineShift(int kind, const int16_t *shift, unsigned lines);
const CtrVideoStats *CtrVideo_GetStats(void);
void CtrScene_Init(void);
void CtrScene_Update(void);
unsigned CtrScene_Mode(void);
void CtrCursor_Init(const void *tiles, const uint16_t *palette);
void CtrCursor_Update(bool visible);
void CtrCursor_GetPosition(int *x, int *y);

/* Pure, SDK-free address/format helpers, also used by host regression tests. */
uint32_t CtrVideo_TextMapOffset(unsigned x, unsigned y, unsigned size);
int CtrVideo_MosaicOrigin(int screen, unsigned size);
uint32_t CtrVideo_Texel(unsigned x, unsigned y, unsigned width);
uint32_t CtrVideo_RGBA8(uint16_t color, bool opaque);
uint16_t CtrVideo_RGBA5551(uint16_t color);
unsigned CtrVideo_ObjTile(unsigned base, unsigned x, unsigned y,
                          unsigned width, bool color256, bool mapping1d);
bool CtrVideo_ObjOpaque(const uint8_t *objVram, unsigned base,
                        unsigned x, unsigned y, unsigned width,
                        bool color256, bool mapping1d);
int32_t CtrVideo_AffineReference(uint32_t value);
#endif
