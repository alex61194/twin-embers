#ifndef CTR_PAD_FOCUS_H
#define CTR_PAD_FOCUS_H

#include <stdint.h>

/* The D-pad on the lower screen. A screen drawn by the port says what a touch at (x, y) would act on (a code >= 0, or -1 for nothing);
 * the targets are found by asking it over the whole screen, so the cursor goes exactly where a finger can, and A is that touch. */
#define CTR_PAD_TARGETS 96
#define CTR_PAD_STEP 3

typedef int (*CtrPadHit)(int x, int y, void *ctx);

typedef struct {
    int code;
    int16_t x, y, w, h;         /* the box round every sample that gave the code */
    int16_t px, py;             /* a sample that gives the code, the one nearest the middle: where A touches */
} CtrPadTarget;

enum { CTR_PAD_UP, CTR_PAD_DOWN, CTR_PAD_LEFT, CTR_PAD_RIGHT };

int CtrPad_Scan(CtrPadHit hit, void *ctx, int width, int height, CtrPadTarget *out, int max);
int CtrPad_Find(const CtrPadTarget *t, int n, int code);                  /* the index of a code, or -1 */
int CtrPad_Move(const CtrPadTarget *t, int n, int from, int dir);         /* the next target that way, or `from` */

#endif
