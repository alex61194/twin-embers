/*
 * Field 3D prototype ("HD-2D lite"), pure math, no libctru: the overworld's
 * ground layer seen from a tilted perspective camera, built with the existing
 * 2D path only (one 1-pixel strip of the layer texture per screen row), plus
 * the projection used to stand sprites and building faces upright.
 *
 * EXPERIMENTAL, not wired into the game, not built into any .3dsx. The idea is
 * original to this file; it shares no code or data with third-party mods.
 * Units: layer pixels (the GBA map, 1 px = 1 world unit, 16 px per metatile).
 */
#ifndef CTR_FIELD3D_H
#define CTR_FIELD3D_H

#include <math.h>
#include <stdbool.h>

typedef struct {
    float pitch;   /* radians below the horizon the camera looks, e.g. 0.95 */
    float height;  /* camera height above the ground, layer px */
    float focal;   /* focal length in screen px */
    float cx, cy;  /* principal point on the 400x240 target */
} CtrField3dCam;

/* One screen row of the ground plane: where in the layer it reads. */
typedef struct {
    bool  ground;   /* false above the horizon / too far: draw backdrop */
    float v;        /* layer row (px) the strip samples, relative to the look-at point */
    float halfSpan; /* layer px sampled to each side of the look-at column */
    float scale;    /* screen px per layer px on this row (>= 0) */
} CtrField3dRow;

static inline CtrField3dCam CtrField3d_DefaultCam(void)
{
    CtrField3dCam c = {0.95f, 150.0f, 330.0f, 200.0f, 96.0f};
    return c;
}

/* Camera sits behind the look-at point (v = 0) and above it. */
static inline CtrField3dRow CtrField3d_Row(const CtrField3dCam *c, int y, float farLimit)
{
    CtrField3dRow r = {false, 0.0f, 0.0f, 0.0f};
    float sp = sinf(c->pitch), cp = cosf(c->pitch), dy = ((float)y + 0.5f - c->cy) / c->focal;
    /* camera at (0, -back, H); the ray of this row is forward + dy * down */
    float fy = cp - dy * sp, fz = -sp - dy * cp;
    float back = c->height * cp / sp, t, gv;

    if (fz >= -1e-4f) return r;
    t = c->height / -fz;
    gv = -back + t * fy;
    if (gv > farLimit) return r;
    r.ground = true;
    r.v = gv;
    r.scale = c->focal / t;
    r.halfSpan = c->cx / r.scale;
    return r;
}

/* A point standing at layer position (u, v) (u from the look-at column) and
 * height h above the ground, to the screen. Returns false behind the camera. */
static inline bool CtrField3d_Project(const CtrField3dCam *c, float u, float v, float h,
                                      float *sx, float *sy, float *scale)
{
    float sp = sinf(c->pitch), cp = cosf(c->pitch), back = c->height * cp / sp;
    float dy = v + back, dz = h - c->height;      /* camera space before pitch */
    float depth = dy * cp - dz * sp;               /* along the view axis */
    float down = dy * sp + dz * cp;                /* screen-down (negative = up) */

    if (depth < 1.0f) return false;
    *scale = c->focal / depth;
    *sx = c->cx + u * *scale;
    *sy = c->cy - down * *scale;
    return true;
}

#endif
