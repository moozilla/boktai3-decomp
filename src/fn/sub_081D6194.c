#include "global.h"
void MonsterBook_SetupPageBackgrounds(u8 *, u32);
void MonsterBook_RefreshPage(u8 *);
void MonsterBook_SetPage(u8 *p, u8 v)
{
    u8 *q = p + 0x24;
    u32 z = 0;
    *q = v;
    *(u8 *)(p + 0xDA7) = z;
    MonsterBook_SetupPageBackgrounds(p, *q + 0xd);
    MonsterBook_RefreshPage(p);
}
