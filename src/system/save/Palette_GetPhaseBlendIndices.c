#include "global.h"
#include "system/clock/sun_clock.h"
// Reads the two blend indices from the table at 08E8795C for gSunClock.phase; twin of Palette_GetStateBlendIndices which indexes by state
extern u8 gUnk_08E8795C[][2];
void Palette_GetPhaseBlendIndices(u16 *first, u16 *second)
{
    *first = gUnk_08E8795C[gSunClock.phase][0];
    *second = gUnk_08E8795C[gSunClock.phase][1];
}
