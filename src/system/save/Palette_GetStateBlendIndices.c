#include "global.h"
#include "effects/palette/palette_controller.h"
extern const u8 gSunClockPaletteBlends[][2];
s32 Palette_GetStateBlendIndices(u16 *from, u16 *to)
{
    *from = gSunClockPaletteBlends[gSunClock.state][0];
    *to = gSunClockPaletteBlends[gSunClock.state][1];
    return 0;
}
