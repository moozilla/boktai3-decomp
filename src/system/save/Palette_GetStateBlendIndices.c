#include "global.h"
#include "system/clock/sun_clock_state.h"
extern const u8 gSunClockPaletteBlends[][2];
s32 Palette_GetStateBlendIndices(u16 *from, u16 *to)
{
    *from = gSunClockPaletteBlends[gSunClock.phase][0];
    *to = gSunClockPaletteBlends[gSunClock.phase][1];
    return 0;
}
