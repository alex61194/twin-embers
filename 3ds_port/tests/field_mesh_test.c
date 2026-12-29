/* The baked field's file, camera and sprites (include/3ds_field_mesh.h). */
#include <stdio.h>
#include <stdlib.h>
#include "3ds_field_mesh.h"

static int sFailed;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++sFailed; } } while (0)
#define NEAR(a, b, e) CHECK(fabsf((float)(a) - (float)(b)) <= (e))

static const struct CtrFieldMeshView kView = {0.7071f, 0.7071f, 0.02f, 0.25f};

typedef struct { float x, y, depth, w; } Seen;

static Seen See(const CtrField3dCamera *camera, float x, float y, float z)
{
    float m[4][4], s[4];

    CtrField3d_Matrix(camera, m);
    for (unsigned r = 0; r < 4; ++r) s[r] = m[r][0] * x + m[r][1] * y + m[r][2] * z + m[r][3];
    return (Seen){s[0] / s[3], s[1] / s[3], s[2] / s[3], s[3]};
}

/* The place on the flat field's canvas of a point of the map, in pixels. */
static float Flat(float map, int pixel, float middle) { return map * 16 - pixel + middle; }

static void Camera(void)
{
    CtrField3dCamera c = CtrField3d_Camera(kView, 200, 152, 400, 240, 0);
    Seen middle = See(&c, 12.5f, 0, 9.5f), north = See(&c, 12.5f, 0, 3), south = See(&c, 12.5f, 0, 13);
    Seen high = See(&c, 12.5f, 2, 9.5f);

    NEAR(middle.x, 200, 0.01f);
    NEAR(middle.y, 117.2f, 0.1f);   /* the player's cell, a little above the middle */
    NEAR(See(&c, 13.5f, 0, 9.75f).x - 200, 16, 0.01f);   /* one cell is 16 pixels where the camera looks */
    CHECK(north.y < middle.y && middle.y < south.y);
    CHECK(north.depth < middle.depth && middle.depth < south.depth);
    CHECK(high.y < middle.y && high.depth > middle.depth);
    /* Nothing the field can show comes near the ends of the depth buffer. */
    CHECK(See(&c, 12.5f, 0, -14).depth > 0.1f && See(&c, 12.5f, 5, 20).depth < 0.95f);

    /* The slider: what is nearer than the ground looked at goes one way, what is further the other. */
    c.eye = 5 * CTR_FIELD3D_EYE;
    CHECK(See(&c, 12.5f, 0, 14).x > 200 && See(&c, 12.5f, 0, 4).x < 200);
    NEAR(See(&c, 12.5f, 0, 9.75f).x, 200, 0.01f);
}

static void Chunks(void)
{
    CtrField3dCamera c = CtrField3d_Camera(kView, 200, 152, 400, 240, 0);
    CtrFieldMeshChunk chunk = {0};
    float m[4][4];
    unsigned wrong = 0;

    CtrField3d_Matrix(&c, m);
    /* No chunk with a point on the screen may be left out. */
    srand(1);
    for (unsigned n = 0; n < 20000; ++n)
    {
        Seen s;
        float p[3];

        for (unsigned a = 0; a < 3; ++a)
        {
            int low = rand() % 12000 - 5000 * (a != 1);
            chunk.low[a] = (int16_t)(a == 1 ? low % 1000 : low);
            chunk.high[a] = (int16_t)(chunk.low[a] + rand() % 1500);
            p[a] = (chunk.low[a] + (chunk.high[a] - chunk.low[a]) * (rand() % 101 / 100.0f)) / 256;
        }
        s = See(&c, p[0], p[1], p[2]);
        if (s.w > 0 && s.x > 0 && s.x < 400 && s.y > 0 && s.y < 240 && !CtrField3d_Visible((const float (*)[4])m, &chunk, 256, 400, 240)) ++wrong;
    }
    CHECK(wrong == 0);
    chunk = (CtrFieldMeshChunk){.low = {60 * 256, 0, 0}, .high = {66 * 256, 256, 6 * 256}};
    CHECK(!CtrField3d_Visible((const float (*)[4])m, &chunk, 256, 400, 240));
}

static void Sprites(void)
{
    const int px = 200, py = 152;
    CtrField3dCamera c = CtrField3d_Camera(kView, px, py, 400, 240, 0);

    for (float z = 1; z < 18; z += 0.37f)
        for (float x = 1; x < 24; x += 0.71f)
        {
            float feetX = Flat(x, px, 200), feetY = Flat(z, py, 120);
            CtrField3dSprite s = CtrField3d_Sprite(&c, feetX, feetY);
            Seen ground = See(&c, x, 0, z), head = See(&c, x, 1.5f, z);
            float headY = (head.y - s.y) / s.scale;

            /* The feet are on their ground (to the whole pixel around the player), in front of it; the rest of the
             * sprite has the depth of an upright card. */
            NEAR(s.scale * feetX + s.x, ground.x, 1.5f);
            NEAR(s.scale * feetY + s.y, ground.y, 1.5f);
            CHECK(s.depthY * feetY + s.depth > ground.depth);
            NEAR(s.depthY * headY + s.depth, head.depth, 0.005f);
            NEAR(s.scale, 1 / ground.w, 0.021f);
        }
    /* The player: own size, on whole pixels, whatever the camera's step. */
    for (int step = 0; step < 16; ++step)
    {
        CtrField3dCamera at = CtrField3d_Camera(kView, px + step, py, 400, 240, 0);
        CtrField3dSprite s = CtrField3d_Sprite(&at, 200, 126);

        CHECK(s.scale == 1 && s.x == floorf(s.x) && s.y == floorf(s.y) && s.x == 0);
    }
    /* In both eyes a sprite moves with its ground. */
    c.eye = 5 * CTR_FIELD3D_EYE;
    {
        CtrField3dSprite s = CtrField3d_Sprite(&c, Flat(6, px, 200), Flat(3, py, 120));
        NEAR(s.scale * Flat(6, px, 200) + s.x, See(&c, 6, 0, 3).x, 0.01f);
    }
}

/* CameraUpdate (field_camera.c) in small: the cell changes as the step begins, the scroll follows the pixels. */
static void Steps(void)
{
    int cell = 7, step = 0, pixel = cell * 16, before = pixel;

    for (int speed = -4; speed <= 4; ++speed)
        for (int frames = 0; speed && frames < 64; ++frames)
        {
            if (step == 0) cell += speed > 0 ? 1 : -1;
            if (step == 0 && 16 % (speed < 0 ? -speed : speed)) { cell -= speed > 0 ? 1 : -1; break; }
            before = pixel;
            pixel += speed;
            step = (step + speed) % 16;
            CHECK(CtrField3d_MapPixel(cell, step, pixel & 511) == pixel + 8);
            /* The scroll of the frame before, still on screen. */
            CHECK(CtrField3d_MapPixel(cell, step, before & 511) == before + 8);
        }
    CHECK(CtrField3d_MapPixel(0, 0, -3) == 5);      /* a shake, at the map's edge */
}

static void File(void)
{
    enum { VERTICES = 3, SIZE = 72 + 28 + 12 + VERTICES * 16 + 16 + 8 * 8 * 2 + 8 * 8 };
    static _Alignas(16) uint8_t data[SIZE + 16];
    CtrFieldMeshHeader h = {.magic = "TEFM", .version = 1, .chunks = 1, .atlasW = 8, .atlasH = 8, .vertices = VERTICES,
                            .indices = 3, .shadeSize = 8, .shadePerCell = 8, .perCell = 256, .perTexel = 32, .view = {0.7f, 0.7f, 0.02f, 0}};
    CtrFieldMeshChunk chunk = {.vertices = VERTICES, .indices = 3};
    uint16_t index[3] = {0, 1, 2};
    CtrFieldMesh mesh;

#define PUT() (memcpy(data, &h, sizeof(h)), memcpy(data + 72, &chunk, sizeof(chunk)), memcpy(data + 112 + 48, index, 6))
    PUT();
    CHECK(CtrFieldMesh_Open(&mesh, data, SIZE));
    CHECK((const uint8_t *)mesh.vertices == data + 112 && (const uint8_t *)mesh.indices == data + 160
          && (const uint8_t *)mesh.atlas == data + 176 && mesh.shade == data + 304);
    CHECK(!CtrFieldMesh_Open(&mesh, data, SIZE - 1) && !CtrFieldMesh_Open(&mesh, data, 20)
          && !CtrFieldMesh_Open(&mesh, data, SIZE + 1) && !CtrFieldMesh_Open(&mesh, data + 4, SIZE));
    index[2] = 3; PUT(); CHECK(!CtrFieldMesh_Open(&mesh, data, SIZE)); index[2] = 2;
    chunk.indices = 6; PUT(); CHECK(!CtrFieldMesh_Open(&mesh, data, SIZE)); chunk.indices = 3;
    chunk.vertex = 0xffffffffu; PUT(); CHECK(!CtrFieldMesh_Open(&mesh, data, SIZE)); chunk.vertex = 0;
    h.vertices = 0x10000000u; PUT(); CHECK(!CtrFieldMesh_Open(&mesh, data, SIZE)); h.vertices = VERTICES;
    h.atlasW = 12; PUT(); CHECK(!CtrFieldMesh_Open(&mesh, data, SIZE)); h.atlasW = 8;
    h.view.narrow = NAN; PUT(); CHECK(!CtrFieldMesh_Open(&mesh, data, SIZE)); h.view.narrow = 0.02f;
    h.version = 2; PUT(); CHECK(!CtrFieldMesh_Open(&mesh, data, SIZE)); h.version = 1;
    PUT(); CHECK(CtrFieldMesh_Open(&mesh, data, SIZE));
}

int main(void)
{
    Camera();
    Chunks();
    Sprites();
    Steps();
    File();
    if (sFailed) return 1;
    puts("PASS field mesh");
    return 0;
}
