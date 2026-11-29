#ifndef GUARD_BOSSES_COUNT_FACING_FLIPS_H
#define GUARD_BOSSES_COUNT_FACING_FLIPS_H

#include "global.h"

/* Sprite flips for the facing quadrant. */
// confidence=low: the same helper appears as BatFlockBat_GetFacingFlips in the bat flock.
static inline void Count_GetFacingFlips(u8 quadrant, u8 *flipX, u8 *flipY)
{
    if (quadrant == 1 || quadrant == 2)
        *flipX = 1;
    else
        *flipX = 0;
    if (quadrant >= 2)
        *flipY = 1;
    else
        *flipY = 0;
}

#endif
