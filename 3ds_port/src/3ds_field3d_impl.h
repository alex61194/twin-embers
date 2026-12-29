/* Part of 3ds_video.c (included there, before ViewBase; kept apart for the 256 KiB source limit): the prototype that
 * shows a town as a baked 3D mesh in place of BG1-3. Uses the compositor's own state; not a header of its own.
 * Without FIELD3D=1 every hook is empty and the field is drawn as always. */
#if CTR_FIELD3D
#include "3ds_field3d.h"

/* The 3D slider's pixels for something 8 cells nearer than the screen. */
#define FIELD3D_STEREO_PIXELS 5.0f

static struct { bool valid; unsigned group, map; int cellX, cellY, stepX, stepY; } sField3dRequest;
static bool sField3dOn, sField3dPlaced, sField3dDepth;
static CtrField3dSprite sField3dSprite;
static CtrEffectOam sMapOamPending[CTR_EFFECT_OAM_COUNT], sMapOamShown[CTR_EFFECT_OAM_COUNT];
static void BlendForget(void);
static void ViewBase(void);

void CtrVideo_MarkMapOamFeet(unsigned index, int x, int y)
{
    if (index >= CTR_EFFECT_OAM_COUNT) return;
    sMapOamPending[index].feetX = (int16_t)x;
    sMapOamPending[index].feetY = (int16_t)y;
    sMapOamPending[index].stands = true;
}

void CtrVideo_SetField3d(bool valid, unsigned group, unsigned map, int cellX, int cellY, int stepX, int stepY)
{
    sField3dRequest.valid = valid;
    sField3dRequest.group = group;
    sField3dRequest.map = map;
    sField3dRequest.cellX = cellX;
    sField3dRequest.cellY = cellY;
    sField3dRequest.stepX = stepX;
    sField3dRequest.stepY = stepY;
}

/* Outside the frame: a mesh may be read here. */
static void Field3dPrepare(void)
{
    sField3dOn = sFieldLayers && sField3dRequest.valid
              && CtrField3d_Load(sField3dRequest.group, sField3dRequest.map);
}

static bool Field3dOn(void) { return sField3dOn; }

static CtrField3dCamera Field3dCamera(void)
{
    /* BG1's scroll, which the field gives its three layers: 8 more down than the camera (FieldUpdateBgTilemapScroll). */
    int x = CtrField3d_MapPixel(sField3dRequest.cellX, sField3dRequest.stepX, (int)Reg(0x14));
    int y = CtrField3d_MapPixel(sField3dRequest.cellY, sField3dRequest.stepY, (int)Reg(0x16) - 8);
    float eye = sParallax > 0 ? 1.0f : sParallax < 0 ? -1.0f : 0.0f;

    return CtrField3d_View(x, y, CTR_GAME_WIDTH, CTR_GAME_HEIGHT, eye * osGet3DSliderState() * FIELD3D_STEREO_PIXELS);
}

/* The mesh in place of the field's three layers. Returns the layers still to be drawn the usual way. */
static unsigned Field3dLayers(unsigned mask)
{
    CtrField3dLook look = {.targetW = 512, .targetH = (float)sSurfaceH, .viewW = CTR_GAME_WIDTH, .viewH = CTR_GAME_HEIGHT,
                           .keep = 255, .tint = {255, 255, 255}};
    CtrField3dCamera camera;

    if (!sField3dOn || sObjWinPass != OBJWIN_NONE) return mask;
    if (!(mask & 14 & (Reg(0) >> 8))) return mask & ~14u;
    if (sDayNightColor != 0xffffffu)
    {
        CtrDayNightGrade grade = CtrDayNight_Grade(sDayNightColor, 0);

        look.keep = grade.keep;
        for (unsigned i = 0; i < 3; ++i) look.tint[i] = (uint8_t)grade.k[i];
    }
    if (sFadeBaseValid && sFadeCoeff)
    {
        look.fadeAmount = Min(sFadeCoeff, 16u) * 255 / 16;
        for (unsigned i = 0; i < 3; ++i) look.fade[i] = (uint8_t)((sFadeTarget >> (5 * i) & 31) * 255 / 31);
    }
    C2D_Flush();
    DayNightEnv(false, 0);
    camera = Field3dCamera();
    sStats.tiles += CtrField3d_Draw(&camera, &look);
    /* Citro2D's program, buffers and stages back; the compositor's own depth state (CtrVideo_Present). */
    C2D_Prepare();
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    BlendForget();
    ViewBase();
    return mask & ~14u;
}

/* The depth of the scene counts for what stands in it. It is read, never written: sprites keep their own order. */
static void Field3dDepth(bool on)
{
    if (on == sField3dDepth) return;
    C2D_Flush();
    if (on) C3D_DepthTest(true, GPU_GEQUAL, GPU_WRITE_COLOR);
    else C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    sField3dDepth = on;
}

/* Whether this sprite stands on the map: it is then drawn where the camera sees its feet. The others (weather, an
 * animation written for the screen) stay flat over everything. */
static bool Field3dObject(unsigned index, unsigned attr0, unsigned attr1)
{
    int x, y;

    sField3dPlaced = false;
    if (!sField3dOn || sObjWinPass != OBJWIN_NONE) return false;
    if (CtrEffectOam_Resolve(sMapOamShown, index, (uint16_t)attr0, (uint16_t)attr1, &x, &y) && sMapOamShown[index].stands)
    {
        CtrField3dCamera camera = Field3dCamera();

        sField3dSprite = CtrField3d_Sprite(&camera, sMapOamShown[index].feetX + CTR_VIEW_X,
                                           sMapOamShown[index].feetY + CTR_VIEW_Y);
        sField3dSprite.x -= sField3dSprite.scale * sLayerShift;
        sField3dPlaced = true;
    }
    Field3dDepth(sField3dPlaced);
    return sField3dPlaced;
}

static void Field3dObjectsEnd(void)
{
    sField3dPlaced = false;
    Field3dDepth(false);
}

/* What goes on top of a sprite's own transform; Citro2D's depth is -1..1, nearer is more. */
static void Field3dMatrix(C3D_Mtx *m)
{
    const CtrField3dSprite *s = &sField3dSprite;

    if (!sField3dPlaced) return;
    m->r[2] = FVec4_Scale(m->r[1], 2 * s->depthY);
    m->r[2].w += 2 * s->depth - 1;
    m->r[0] = FVec4_Scale(m->r[0], s->scale);
    m->r[0].w += s->x;
    m->r[1] = FVec4_Scale(m->r[1], s->scale);
    m->r[1].w += s->y;
}

static void Field3dView(void)
{
    C3D_Mtx m;

    if (!sField3dPlaced) return;
    Mtx_Identity(&m);
    Field3dMatrix(&m);
    C2D_ViewRestore(&m);
}
#else
void CtrVideo_SetField3d(bool valid, unsigned group, unsigned map, int cellX, int cellY, int stepX, int stepY)
{ (void)valid; (void)group; (void)map; (void)cellX; (void)cellY; (void)stepX; (void)stepY; }
void CtrVideo_MarkMapOamFeet(unsigned index, int x, int y) { (void)index; (void)x; (void)y; }
#define CtrField3d_Exit() ((void)0)
#define Field3dPrepare() ((void)0)
#define Field3dOn() false
#define Field3dLayers(mask) (mask)
#define Field3dObject(index, attr0, attr1) false
#define Field3dObjectsEnd() ((void)0)
#define Field3dMatrix(m) ((void)0)
#define Field3dView() ((void)0)
#endif
