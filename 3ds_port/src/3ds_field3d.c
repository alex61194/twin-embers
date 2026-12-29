/* Prototype: draws a baked field mesh. See 3ds_field_mesh.h and 3ds_field3d.h. */
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>

#include "3ds_field3d.h"
#include "3ds_log.h"
#include "3ds_field3d_shbin.h"

static CtrFieldMesh sMesh;
static void *sFile;
static C3D_Tex sAtlas, sShade;
static int sLoaded = -1, sRefused = -1;
static DVLB_s *sBinary;
static shaderProgram_s sProgram;
static int sClip, sAtlasScale, sShadeScale, sFixed;

static void Unload(void)
{
    if (sAtlas.data) C3D_TexDelete(&sAtlas);
    if (sShade.data) C3D_TexDelete(&sShade);
    linearFree(sFile);
    memset(&sAtlas, 0, sizeof(sAtlas));
    memset(&sShade, 0, sizeof(sShade));
    sFile = NULL;
    sLoaded = -1;
}

static bool ShaderReady(void)
{
    if (sBinary) return true;
    sBinary = DVLB_ParseFile((u32 *)_3ds_field3d_shbin, _3ds_field3d_shbin_size);
    if (!sBinary) return false;
    if (shaderProgramInit(&sProgram) || shaderProgramSetVsh(&sProgram, &sBinary->DVLE[0]))
    {
        shaderProgramFree(&sProgram);
        DVLB_Free(sBinary);
        sBinary = NULL;
        return false;
    }
    sClip = shaderInstanceGetUniformLocation(sProgram.vertexShader, "clip");
    sAtlasScale = shaderInstanceGetUniformLocation(sProgram.vertexShader, "atlas");
    sShadeScale = shaderInstanceGetUniformLocation(sProgram.vertexShader, "shade");
    sFixed = shaderInstanceGetUniformLocation(sProgram.vertexShader, "fixed");
    return true;
}

static const char *LoadFile(const char *path, unsigned group, unsigned map)
{
    const CtrFieldMeshHeader *h;
    const char *problem = NULL;
    long size = 0;
    FILE *file = fopen(path, "rb");

    if (!file) return "no file";
    if (fseek(file, 0, SEEK_END) || (size = ftell(file)) <= 0 || size > (long)CTR_FIELD_MESH_MAX || fseek(file, 0, SEEK_SET))
        problem = "bad size";
    else if (!(sFile = linearMemAlign((size_t)size, 0x80)))
        problem = "no linear memory";
    else if (fread(sFile, 1, (size_t)size, file) != (size_t)size)
        problem = "read error";
    fclose(file);
    if (problem) return problem;
    if (!CtrFieldMesh_Open(&sMesh, sFile, (size_t)size)) return "not a mesh this build reads";
    h = sMesh.header;
    if (h->group != group || h->map != map) return "another map's mesh";
    if (!C3D_TexInit(&sAtlas, h->atlasW, h->atlasH, GPU_RGBA5551)) return "no memory for the atlas";
    if (!C3D_TexInit(&sShade, h->shadeSize, h->shadeSize, GPU_L8)) return "no memory for the shade map";
    C3D_TexUpload(&sAtlas, sMesh.atlas);
    C3D_TexUpload(&sShade, sMesh.shade);
    C3D_TexFlush(&sAtlas);
    C3D_TexFlush(&sShade);
    C3D_TexSetFilter(&sAtlas, GPU_LINEAR, GPU_LINEAR);
    C3D_TexSetFilter(&sShade, GPU_LINEAR, GPU_LINEAR);
    C3D_TexSetWrap(&sAtlas, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
    C3D_TexSetWrap(&sShade, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);
    GSPGPU_FlushDataCache(sFile, (u32)size);
    return ShaderReady() ? NULL : "shader refused";
}

bool CtrField3d_Load(unsigned group, unsigned map)
{
    int id = (int)(group << 8 | map);
    const char *problem;
    char path[64];

    if (id == sLoaded) return true;
    if (id == sRefused) return false;
    snprintf(path, sizeof(path), "sdmc:/3ds/twinembers/field3d/%02x%02x.tefm", group & 255, map & 255);
    /* The mesh in memory stays while a map without one is on screen: going back to it is free. */
    {
        FILE *file = fopen(path, "rb");

        if (!file) { sRefused = id; return false; }
        fclose(file);
    }
    /* Nothing may still be reading the old one. */
    C3D_FrameSync();
    Unload();
    problem = LoadFile(path, group, map);
    if (problem)
    {
        CtrLog_Write(CTR_LOG_ERROR, "FIELD3D %s: %s", path, problem);
        Unload();
        sRefused = id;
        return false;
    }
    sLoaded = id;
    CtrLog_Write(CTR_LOG_VIDEO, "FIELD3D %s: %lu vertices, %lu triangles, linear free=%lu", path,
                 (unsigned long)sMesh.header->vertices, (unsigned long)sMesh.header->indices / 3,
                 (unsigned long)linearSpaceFree());
    return true;
}

CtrField3dCamera CtrField3d_View(int pixelX, int pixelY, int width, int height, float parallax)
{
    return CtrField3d_Camera(sMesh.header->view, pixelX, pixelY, width, height, parallax);
}

static u32 Color(const uint8_t rgb[3], unsigned alpha)
{
    return rgb[0] | (u32)rgb[1] << 8 | (u32)rgb[2] << 16 | (u32)alpha << 24;
}

static void Stages(const CtrFieldMeshHeader *h, const CtrField3dLook *look)
{
    static const uint8_t none[3];
    uint8_t shade[3];
    C3D_TexEnv *env;

    for (unsigned i = 0; i < 3; ++i)
        shade[i] = (uint8_t)(h->shade[i] <= 0 ? 0 : h->shade[i] >= 1 ? 255 : h->shade[i] * 255 + 0.5f);
    /* 0: what the shade map takes away. 1: the baked light without it. 2: times the picture, at its real strength. */
    env = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE1, GPU_CONSTANT, 0);
    C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
    C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0, 0, 0);
    C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
    C3D_TexEnvColor(env, Color(shade, 255));
    env = C3D_GetTexEnv(1);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_RGB, GPU_PRIMARY_COLOR, GPU_PREVIOUS, 0);
    C3D_TexEnvOpRgb(env, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_ONE_MINUS_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR);
    C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
    env = C3D_GetTexEnv(2);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_RGB, GPU_PREVIOUS, GPU_TEXTURE0, 0);
    C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
    C3D_TexEnvScale(env, C3D_RGB, h->light >= 4 ? GPU_TEVSCALE_4 : h->light >= 2 ? GPU_TEVSCALE_2 : GPU_TEVSCALE_1);
    /* 3 and 4: the hour, as the flat field takes it (DayNightEnv). */
    env = C3D_GetTexEnv(3);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_RGB, GPU_PREVIOUS, GPU_PREVIOUS, GPU_CONSTANT);
    C3D_TexEnvOpRgb(env, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_G, GPU_TEVOP_RGB_SRC_ALPHA);
    C3D_TexEnvFunc(env, C3D_RGB, GPU_INTERPOLATE);
    C3D_TexEnvColor(env, Color(none, look->keep));
    env = C3D_GetTexEnv(4);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_RGB, GPU_PREVIOUS, GPU_CONSTANT, 0);
    C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
    C3D_TexEnvColor(env, Color(look->tint, 255));
    /* 5: the screen's fade, which reaches the flat field through its palette. */
    env = C3D_GetTexEnv(5);
    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(env, C3D_RGB, GPU_CONSTANT, GPU_PREVIOUS, GPU_CONSTANT);
    C3D_TexEnvOpRgb(env, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA);
    C3D_TexEnvFunc(env, C3D_RGB, GPU_INTERPOLATE);
    C3D_TexEnvColor(env, Color(look->fade, look->fadeAmount));
}

unsigned CtrField3d_Draw(const CtrField3dCamera *camera, const CtrField3dLook *look)
{
    const CtrFieldMeshHeader *h = sMesh.header;
    C3D_AttrInfo attr;
    C3D_BufInfo buf;
    C3D_Mtx clip;
    float m[4][4], cells;
    unsigned triangles = 0;

    if (sLoaded < 0) return 0;
    CtrField3d_Matrix(camera, m);
    /* Canvas pixels to the target's clip space, and depth 0..1 to the 0..-w Citro3D's depth map turns round. */
    for (unsigned i = 0; i < 4; ++i)
    {
        clip.r[0].c[3 - i] = m[0][i] * 2 / look->targetW - m[3][i];
        clip.r[1].c[3 - i] = m[3][i] - m[1][i] * 2 / look->targetH;
        clip.r[2].c[3 - i] = -m[2][i];
        clip.r[3].c[3 - i] = m[3][i];
    }
    cells = (float)h->shadePerCell / h->shadeSize;

    C3D_BindProgram(&sProgram);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, sClip, &clip);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, sAtlasScale, 1.0f / h->atlasW, -1.0f / h->atlasH, 0, 1);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, sShadeScale, cells, -cells, -h->west * cells, h->north * cells);
    C3D_FVUnifSet(GPU_VERTEX_SHADER, sFixed, 1.0f / h->perCell, 1.0f / h->perTexel, 1.0f / 255, 0);
    AttrInfo_Init(&attr);
    AttrInfo_AddLoader(&attr, 0, GPU_SHORT, 4);
    AttrInfo_AddLoader(&attr, 1, GPU_SHORT, 2);
    AttrInfo_AddLoader(&attr, 2, GPU_UNSIGNED_BYTE, 4);
    C3D_SetAttrInfo(&attr);
    C3D_TexBind(0, &sAtlas);
    C3D_TexBind(1, &sShade);
    Stages(h, look);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_AlphaTest(true, GPU_GREATER, 127);
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
    C3D_DepthTest(true, GPU_GEQUAL, GPU_WRITE_ALL);
    for (unsigned c = 0; c < h->chunks; ++c)
    {
        const CtrFieldMeshChunk *chunk = sMesh.chunks + c;

        if (!CtrField3d_Visible((const float (*)[4])m, chunk, h->perCell, look->viewW, look->viewH)) continue;
        BufInfo_Init(&buf);
        BufInfo_Add(&buf, sMesh.vertices + chunk->vertex, sizeof(CtrFieldMeshVertex), 3, 0x210);
        C3D_SetBufInfo(&buf);
        C3D_DrawElements(GPU_TRIANGLES, (int)chunk->indices, C3D_UNSIGNED_SHORT, sMesh.indices + chunk->index);
        triangles += chunk->indices / 3;
    }
    return triangles;
}

void CtrField3d_Exit(void)
{
    Unload();
    sRefused = -1;
    if (!sBinary) return;
    shaderProgramFree(&sProgram);
    DVLB_Free(sBinary);
    sBinary = NULL;
}
