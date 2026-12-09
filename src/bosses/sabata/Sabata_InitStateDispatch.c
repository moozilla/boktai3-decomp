#include "global.h"
static u32 sSabataStateDispatch[] = {0,         0x817D5E5, 0x817D7AD, 0x817DA1D, 0x817E6E1,
                                     0x817EA71, 0x817EB35, 0x817EBB5, 0x817EF6D, 0x817DDC9,
                                     0x817DF75, 0x817E379, 0x817E041, 0x817E5B1, 0x817F331,
                                     0x817F0AD, 0x817F21D};
struct T {
    u8 p0[0x90];
    u32 w90;
    u8 p1[0xa2 - 0x94];
    u8 ba2;
    u8 p2;
    u32 wa4;
    u8 p3[0xaa - 0xa8];
    u8 baa;
    u8 bab;
    u8 p4[0xb1 - 0xac];
    u8 bb1;
    u8 p5[0x100 - 0xb2];
    u32 w100;
};
u32 Sabata_InitStateDispatch(struct T *p)
{
    if ((u8)(p->baa - 1) > 0x10)
        return 0;
    {
        u32 v = sSabataStateDispatch[p->baa];
        p->bab = p->baa;
        p->w100 = v;
        p->w90 = 0;
        p->bb1 = 1;
        p->ba2 = 0;
        p->wa4 = 0;
        return 1;
    }
}
