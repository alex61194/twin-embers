#ifndef CTR_EFFECT_OAM_H
#define CTR_EFFECT_OAM_H
#include <stdbool.h>
#include <stdint.h>

/* Screen-authored field actors retain signed coordinates before GBA OAM
 * truncates them. Entries are published with the matching OAM transfer. */
#define CTR_EFFECT_OAM_COUNT 128
typedef struct {
    int16_t x, y;
    uint16_t attr0, attr1;
    bool valid;
#if CTR_FIELD3D
    bool stands;            /* feetX, feetY are set (CtrVideo_MarkMapOamFeet) */
    int16_t feetX, feetY;
#endif
} CtrEffectOam;

static inline int CtrEffectOam_Near(int raw, int reference, unsigned period)
{
    unsigned mask = period - 1;
    int delta = (int)(((unsigned)(raw - reference) + period / 2) & mask)
              - (int)(period / 2);
    return reference + delta;
}

static inline bool CtrEffectOam_Resolve(const CtrEffectOam *entries, unsigned index,
                                      uint16_t attr0, uint16_t attr1, int *x, int *y)
{
    if (index >= CTR_EFFECT_OAM_COUNT || !entries[index].valid
        || entries[index].attr0 != attr0 || entries[index].attr1 != attr1)
        return false;
    *x = entries[index].x;
    *y = entries[index].y;
    return true;
}

void CtrVideo_ClearEffectOam(void);
void CtrVideo_MarkEffectOam(unsigned index, uint16_t attr0, uint16_t attr1, int x, int y);
/* Every other map sprite (people, items, field effects) keeps its true canvas
 * position the same way, so one that is off the view stays off it instead of
 * coming back a turn of OAM (512 x 256) away, on the other side of the screen.
 * Cleared and committed with the effect entries. */
void CtrVideo_MarkMapOam(unsigned index, uint16_t attr0, uint16_t attr1, int x, int y);
/* After marking an entry of a map sprite: where the whole sprite touches the ground, on the same canvas and without
 * its hop, so the pieces of one sprite share a place. Only the 3D field (3ds_field_mesh.h, FIELD3D=1) keeps it. */
void CtrVideo_MarkMapOamFeet(unsigned index, int x, int y);
void CtrVideo_CommitEffectOam(void);
#endif
