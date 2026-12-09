#include "global.h"
extern const u16 gSolarLevelLowerBounds[];
u16 Solar_GetLevelLowerBound(u32 i)
{
    return gSolarLevelLowerBounds[i];
}
