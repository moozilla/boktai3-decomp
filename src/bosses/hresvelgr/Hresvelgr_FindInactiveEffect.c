#include "global.h"
#include "engine/ram.h"
struct E {
    u32 fl;
    u8 f[0x50 - 4];
    u16 h;
    u8 g[0x5c - 0x52];
};
struct G {
    u8 f[0x58];
    u8 n;
    u8 g[3];
    struct E e[32];
};
struct E *Hresvelgr_FindInactiveEffect(void)
{
    struct G *g = gMotionEntryManager;
    struct E *e;
    s32 i;
    if (g->n > 0x1f)
        return 0;
    e = g->e;
    for (i = 0; i < 32; e++, i++) {
        if (e->h == 0 && (e->fl & 1) != 0)
            return e;
    }
    return 0;
}
