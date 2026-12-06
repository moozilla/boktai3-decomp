#include "global.h"
#include "gba/io_reg.h"
// Writes HOFS and VOFS only for backgrounds 2 and 3 and ignores 0 and 1
void Video_SetAffineBgOffset(s32 bg, u32 x, u32 y)
{
    vu16 *reg;
    switch (bg) {
        case 0:
        case 1:
            return;
        case 2:
            reg = (vu16 *)REG_ADDR_BG2HOFS;
            break;
        case 3:
            reg = (vu16 *)REG_ADDR_BG3HOFS;
            break;
        default:
            return;
    }
    *reg++ = x;
    *reg = y;
}
