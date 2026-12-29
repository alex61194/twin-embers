#ifndef CTR_FIELD3D_H
#define CTR_FIELD3D_H
#include "3ds_field_mesh.h"
/* The GPU side of 3ds_field_mesh.h, built with FIELD3D=1 only. */

/* Outside the frame: keeps the mesh of this map (sdmc:/3ds/twinembers/field3d/GGMM.tefm, group and number in hex) in
 * memory. False if there is none; asking again for the same map costs nothing. */
bool CtrField3d_Load(unsigned group, unsigned map);

/* The camera of the mesh in memory, over a pixel of the map. */
CtrField3dCamera CtrField3d_View(int pixelX, int pixelY, int width, int height, float parallax);

typedef struct
{
    float targetW, targetH;             /* the render target; the view is its top left */
    float viewW, viewH;
    unsigned keep;                      /* the hour, as CtrDayNight_Grade gives it; 255 and white for none */
    uint8_t tint[3], fade[3];
    unsigned fadeAmount;                /* 0-255, towards `fade` */
} CtrField3dLook;

/* Draws the mesh with its own shader and leaves the depth of the scene behind. Citro2D must be flushed before, and
 * prepared again after. Returns the triangles sent. */
unsigned CtrField3d_Draw(const CtrField3dCamera *camera, const CtrField3dLook *look);
void CtrField3d_Exit(void);
#endif
