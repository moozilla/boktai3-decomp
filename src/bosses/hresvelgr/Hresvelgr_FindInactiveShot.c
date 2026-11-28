#include "global.h"
#include "engine/ram.h"
struct E {
    u32 fl;
    u8 f[0x8a - 4];
    u16 h;
    u8 g[0x90 - 0x8c];
};
struct G {
    u8 f[0x3c];
    u32 n;
    u8 g[8];
    struct E e[32];
};
struct E *Hresvelgr_FindInactiveShot(void)
{
    struct G *g = gDirectionBurstEmitter;
    struct E *e;
    s32 i;
    if (g->n > 31)
        return 0;
    e = g->e;
    for (i = 0; i < 32; e++, i++) {
        if ((e->fl & 1) && e->h == 0)
            return e;
    }
    return 0;
}
