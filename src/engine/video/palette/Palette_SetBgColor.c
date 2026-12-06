#include "global.h"
// Writes one color into BG palette RAM at bank and index
void Palette_SetBgColor(s32 pal, s32 idx, u16 color)
{
    ((u16 *)BG_PLTT)[pal * 16 + idx] = color;
}
