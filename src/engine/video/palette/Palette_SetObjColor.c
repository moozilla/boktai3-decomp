#include "global.h"
// Writes one color into OBJ palette RAM at bank and index
void Palette_SetObjColor(s32 pal, s32 idx, u16 color)
{
    ((u16 *)OBJ_PLTT)[pal * 16 + idx] = color;
}
