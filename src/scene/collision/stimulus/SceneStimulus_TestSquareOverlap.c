#include "global.h"
int abs(int);

/* Two squares (centers and half sizes) overlap when both axis distances are below the sum of
 * the half sizes. */
s32 SceneStimulus_TestSquareOverlap(s32 x1, s32 z1, s32 halfSize1, s32 x2, s32 z2, s32 halfSize2)
{
    s32 dx = abs(x1 - x2);
    s32 dz = abs(z1 - z2);
    halfSize1 += halfSize2;
    if (dx < halfSize1 && dz < halfSize1)
        return 1;
    return 0;
}
