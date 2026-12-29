#ifndef CTR_FIELD_MESH_H
#define CTR_FIELD_MESH_H
/*
 * Prototype: a town as a baked 3D mesh, seen by a fixed tilted camera, in place of the field's background layers.
 * This header is the part that needs no GPU: the mesh file's layout, the camera, and where a flat sprite goes.
 *
 * Units are map cells (16 pixels): x east, y up, z south, (0, 0) the north-west corner of the map.
 *
 * The file is little-endian: a header, the chunk table, then - each at a multiple of 16 - the vertices followed by
 * their indices, and the two textures, already in the GPU's 8x8 tiles.
 */
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define CTR_FIELD_MESH_VERSION 1
#define CTR_FIELD_MESH_CHUNKS 256
#define CTR_FIELD_MESH_MAX (4u << 20)

typedef struct
{
    char magic[4];                      /* "TEFM" */
    uint16_t version, group, map, chunks, atlasW, atlasH;
    uint32_t vertices, indices;
    int16_t west, north, east, south;   /* the cells the shade map covers from its first texel */
    uint16_t shadeSize, shadePerCell;   /* its side in texels, and texels per cell */
    uint16_t perCell, perTexel;         /* fixed point of a vertex's position and texture coordinates */
    float shade[3];                     /* what the ground loses, per channel, where the shade map is 1 */
    float light;                        /* vertex colours are stored divided by this */
    struct CtrFieldMeshView
    {
        float up;                       /* what a cell north adds to the screen's height, in cells */
        float rise;                     /* what a cell of height adds to it */
        float narrow;                   /* how fast things grow towards the camera, per cell */
        float ahead;                    /* how far south of the player's cell the camera looks, in cells */
    } view;                             /* the camera the mesh was baked for: what it never sees is not there */
} CtrFieldMeshHeader;

typedef struct
{
    int16_t x, y, z, ground;            /* ground 1: the shade map falls on it */
    int16_t u, v;                       /* atlas texels from its top left */
    uint8_t color[4];
} CtrFieldMeshVertex;

typedef struct
{
    uint32_t vertex, vertices, index, indices;
    int16_t low[3], high[3];
} CtrFieldMeshChunk;

_Static_assert(sizeof(CtrFieldMeshHeader) == 72, "mesh header layout");
_Static_assert(sizeof(CtrFieldMeshVertex) == 16, "mesh vertex layout");
_Static_assert(sizeof(CtrFieldMeshChunk) == 28, "mesh chunk layout");

typedef struct
{
    const CtrFieldMeshHeader *header;
    const CtrFieldMeshChunk *chunks;
    const CtrFieldMeshVertex *vertices;
    const uint16_t *indices, *atlas;
    const uint8_t *shade;
} CtrFieldMesh;

static inline bool CtrFieldMesh_TextureSide(unsigned side)
{
    return side >= 8 && side <= 1024 && (side & (side - 1)) == 0;
}

/* Points `mesh` into a whole file in memory. False if anything in it does not add up: a file from the SD card is
 * never trusted to index past its own end. */
static inline bool CtrFieldMesh_Open(CtrFieldMesh *mesh, const void *data, size_t size)
{
    const uint8_t *bytes = data;
    const CtrFieldMeshHeader *h = data;
    size_t at;

    if (size < sizeof(*h) || size > CTR_FIELD_MESH_MAX || ((uintptr_t)data & 15)) return false;
    if (memcmp(h->magic, "TEFM", 4) || h->version != CTR_FIELD_MESH_VERSION) return false;
    if (!h->chunks || h->chunks > CTR_FIELD_MESH_CHUNKS || !h->perCell || !h->perTexel || !h->shadePerCell) return false;
    if (!CtrFieldMesh_TextureSide(h->atlasW) || !CtrFieldMesh_TextureSide(h->atlasH)
        || !CtrFieldMesh_TextureSide(h->shadeSize)) return false;
    if (!(h->view.up > 0 && h->view.up < 1 && h->view.rise > 0 && h->view.rise < 1
          && h->view.narrow >= 0 && h->view.narrow < 0.05f && fabsf(h->view.ahead) < 4)) return false;
    if (h->vertices > CTR_FIELD_MESH_MAX / sizeof(CtrFieldMeshVertex) || h->indices > CTR_FIELD_MESH_MAX / 2) return false;
    at = (sizeof(*h) + h->chunks * sizeof(CtrFieldMeshChunk) + 15) & ~(size_t)15;
    mesh->header = h;
    mesh->chunks = (const CtrFieldMeshChunk *)(h + 1);
    mesh->vertices = (const CtrFieldMeshVertex *)(bytes + at);
    at += h->vertices * sizeof(CtrFieldMeshVertex);
    mesh->indices = (const uint16_t *)(bytes + at);
    at = (at + h->indices * 2u + 15) & ~(size_t)15;
    mesh->atlas = (const uint16_t *)(bytes + at);
    at += (size_t)h->atlasW * h->atlasH * 2;
    mesh->shade = bytes + at;
    at += (size_t)h->shadeSize * h->shadeSize;
    if (at != size) return false;
    for (unsigned c = 0; c < h->chunks; ++c)
    {
        const CtrFieldMeshChunk *chunk = mesh->chunks + c;

        if (chunk->vertices > 65536 || chunk->vertex > h->vertices || chunk->vertices > h->vertices - chunk->vertex
            || chunk->index > h->indices || chunk->indices > h->indices - chunk->index || chunk->indices % 3)
            return false;
        for (uint32_t i = 0; i < chunk->indices; ++i)
            if (mesh->indices[chunk->index + i] >= chunk->vertices) return false;
    }
    return true;
}

/* The camera only slides over the ground: its tilt and its lens come with the mesh. A cell is 16 pixels where it looks. */
#define CTR_FIELD3D_CELL 16.0f
#define CTR_FIELD3D_DEPTH (1.0f / 64)   /* of the depth buffer, per cell */
#define CTR_FIELD3D_EYE (1.0f / 8)      /* of the 3D slider's pixels, per cell */

typedef struct
{
    float x, z;                         /* the ground point under the middle of the view */
    float centerX, centerY;             /* where it is on the canvas */
    float eye;                          /* pixels a cell nearer moves sideways */
    struct CtrFieldMeshView view;
} CtrField3dCamera;

/* pixelX, pixelY: the map pixel under the middle of the canvas. */
static inline CtrField3dCamera CtrField3d_Camera(struct CtrFieldMeshView view, int pixelX, int pixelY, int width, int height,
                                                 float parallax)
{
    return (CtrField3dCamera){pixelX / 16.0f, pixelY / 16.0f + view.ahead, width / 2.0f, height / 2.0f,
                              parallax * CTR_FIELD3D_EYE, view};
}

/* Screen pixels and depth (0..1, nearer is more) times w. The rows of the matrix that takes a point there. */
static inline void CtrField3d_Matrix(const CtrField3dCamera *camera, float m[4][4])
{
    const float n = camera->view.narrow, up = camera->view.up, rise = camera->view.rise;
    /* near = (z - cz) * rise + y * up, w = 1 - near * n */
    const float near[4] = {0, up, rise, -camera->z * rise};
    const float right[4] = {CTR_FIELD3D_CELL, 0, 0, -camera->x * CTR_FIELD3D_CELL};
    const float down[4] = {0, -rise * CTR_FIELD3D_CELL, up * CTR_FIELD3D_CELL,
                           -camera->z * up * CTR_FIELD3D_CELL};

    for (unsigned i = 0; i < 4; ++i)
    {
        m[3][i] = (i == 3) - near[i] * n;
        m[0][i] = right[i] + camera->eye * near[i] + camera->centerX * m[3][i];
        m[1][i] = down[i] + camera->centerY * m[3][i];
        m[2][i] = CTR_FIELD3D_DEPTH * near[i] + 0.5f * m[3][i];
    }
}

/* Whether a chunk's box can touch the canvas. */
static inline bool CtrField3d_Visible(const float m[4][4], const CtrFieldMeshChunk *chunk, float perCell,
                                      float width, float height)
{
    unsigned out = 15;

    for (unsigned corner = 0; corner < 8 && out; ++corner)
    {
        float p[3], s[4];

        for (unsigned a = 0; a < 3; ++a)
            p[a] = ((corner >> a & 1) ? chunk->high[a] : chunk->low[a]) / perCell;
        for (unsigned r = 0; r < 4; ++r)
            s[r] = m[r][0] * p[0] + m[r][1] * p[1] + m[r][2] * p[2] + m[r][3];
        out &= (s[0] < 0) | (s[0] > width * s[3]) << 1 | (s[1] < 0) << 2 | (s[1] > height * s[3]) << 3;
    }
    return !out;
}

/*
 * A sprite stands on the ground at its feet, facing the camera, at the size of that place. Its canvas pixel (X, Y)
 * goes to (scale * X + x, scale * Y + y), at the depth depthY * Y + depth: a sprite is an upright card, so its head is
 * nearer the camera than its feet, and a roof behind it does not cut it.
 */
typedef struct { float scale, x, y, depthY, depth; } CtrField3dSprite;

#define CTR_FIELD3D_SPRITE_NEARER 0.2f  /* cells: feet stay above the ground they stand on */

/* feetX, feetY: canvas pixels, where the flat field shows the feet. */
static inline CtrField3dSprite CtrField3d_Sprite(const CtrField3dCamera *camera, float feetX, float feetY)
{
    /* The flat field's pixels are the map's, with the camera's cell in the middle of the canvas. */
    const float up = camera->view.up, rise = camera->view.rise, narrow = camera->view.narrow;
    float dx = (feetX - camera->centerX) / 16, dz = (feetY - camera->centerY) / 16 - camera->view.ahead;
    float near = dz * rise, w = 1 - near * narrow;
    float x = camera->centerX + (dx * CTR_FIELD3D_CELL + camera->eye * near) / w;
    float y = camera->centerY + dz * up * CTR_FIELD3D_CELL / w;
    CtrField3dSprite s = {.scale = 1 / w};

    /* Around the player it is its own size to a hair: whole pixels there, so walking does not make it shimmer. */
    if (fabsf(s.scale - 1) < 0.02f)
    {
        s.scale = 1;
        x = floorf(x + 0.5f) + (feetX - floorf(feetX));
        y = floorf(y + 0.5f) + (feetY - floorf(feetY));
    }
    s.x = x - s.scale * feetX;
    s.y = y - s.scale * feetY;
    /* The depth an upright wall there gains per screen row: exact, as a plane's depth is linear on the screen. */
    s.depthY = -s.scale * up / w * CTR_FIELD3D_DEPTH / CTR_FIELD3D_CELL
             / (rise - dz * up * up * narrow / w);
    s.depth = 0.5f + (near + CTR_FIELD3D_SPRITE_NEARER) / w * CTR_FIELD3D_DEPTH - s.depthY * feetY;
    return s;
}

/*
 * The map pixel under the middle of the canvas, on one axis: the player's cell, how far into the step the camera is
 * (gFieldCamera: -15..15, and the cell is already the one it is going to) and the background scroll the frame shows.
 * The scroll says the exact pixel but only within a cell, and it is what the sprites of the same frame follow; the
 * game's own position may be a frame ahead of it.
 */
static inline int CtrField3d_MapPixel(int cell, int step, int scroll)
{
    int pixel = cell * 16 + step - (step > 0 ? 16 : step < 0 ? -16 : 0);
    int off = (scroll - pixel) & 15;

    return pixel + (off >= 8 ? off - 16 : off) + 8;
}
#endif
