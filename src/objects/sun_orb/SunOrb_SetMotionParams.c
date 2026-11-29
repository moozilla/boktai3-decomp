#include "global.h"

void SunOrb_SetMotionParams(u8 *p, u16 a, u32 b, u8 c, u8 d)
{
    *(u16 *)(p + 2) = a;
    *(u32 *)(p + 0x18) = b;
    *(p + 6) = c;
    *(p + 0xC) = d;
}
