#include "global.h"
// Returns the terrain column (x>>5 with x clamped at 0) of a position
s32 Terrain_GetColumnIndex(s16 *position)
{
    s32 x = position[0] < 0 ? 0 : position[0];
    return x >> 5;
}
