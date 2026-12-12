#include "engine/ewram_layout.h"
#include "engine/video/render.h"

u16 *Palette_GetBackgroundBuffer(void)
{
    return EWRAM_WORK->backgroundPalette;
}
