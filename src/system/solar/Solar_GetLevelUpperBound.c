#include "global.h"
extern const u16 gSolarLevelUpperBounds[];
u16 Solar_GetLevelUpperBound(u32 i)
{
    return gSolarLevelUpperBounds[i];
}
