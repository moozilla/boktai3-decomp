#include "global.h"

s32 Div(s32, s32);
u16 *Bg_GetWrappedTilemapEntry(u32, u32, u32);
void PanelText_DrawDecimal(s32 value, s32 divisor, u32 x, u32 y, s32 style)
{
    s32 base = 0x21;
    u16 *cell;
    s32 remaining;
    if (style == 0)
        base = 0x11;
    cell = Bg_GetWrappedTilemapEntry(3, x, y);
    remaining = value;
    while (divisor > 0) {
        s32 digit = Div(remaining, divisor);
        *cell++ = digit + base;
        remaining -= divisor * digit;
        divisor = Div(divisor, 10);
    }
}
