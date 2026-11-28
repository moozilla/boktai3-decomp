#include "global.h"
s32 CoffinBike_GetHorizontalBounds(s32, u32 *, u32 *);
void ScenePool_ReadActorBounds(s32 i, u32 *left, u32 *right, u32 *regions)
{
    if (CoffinBike_GetHorizontalBounds(i, left, right) < 0) {
        *left = 0;
        *right = 0;
        regions[0] = 0;
        regions[1] = 0;
    } else {
        regions[0] = *left >> 24;
        regions[1] = *right >> 24;
    }
}
