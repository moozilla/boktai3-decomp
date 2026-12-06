#include "global.h"
s32 Div(s32, s32);
u16 *Hud_GetTilemapCell(s32, s32, s32);
extern u16 gBgPaletteBank13Color12;
void StatGauge_Draw(s32 style, s32 x, s32 y, s32 current, s32 maximum, s32 attr)
{
    s32 whole;
    s32 partial;
    s32 filled;
    s32 empty;
    u16 *out;
    s32 i;
    if (current == 0) {
        whole = 0;
        partial = 0;
    } else {
        s32 units = Div((current - 1) * 79, maximum - 1) + 1;
        whole = units >> 3;
        partial = units - (whole << 3);
    }
    if (style == 0) {
        filled = 0x53;
        empty = 0x4B;
        out = Hud_GetTilemapCell(0, x, y);
    } else {
        filled = 0x73;
        empty = 0x6B;
        out = Hud_GetTilemapCell(0, x - 1, y);
    }
    if (gBgPaletteBank13Color12 != attr)
        gBgPaletteBank13Color12 = attr;
    for (i = 0; i < whole; i++) {
        *out++ = filled | 0xd000;
    }

    if (partial) {
        s32 offset = partial - 8;
        *out++ = (filled - offset) | 0xd000;
        i++;
    }
    for (; i < 10; i++)
        *out++ = empty | 0xd000;
}
