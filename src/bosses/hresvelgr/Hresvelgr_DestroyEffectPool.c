#include "global.h"
#include "engine/ram.h"

struct E {
    u8 f[4];
    u8 a;
    u8 g[0x5c - 5];
};
struct Pool {
    u8 f[0x5c];
    struct E e[32];
};
void Sprite_Remove(void *);

void Hresvelgr_DestroyEffectPool(struct Pool *pool)
{
    s32 i;
    struct E *e = pool->e;
    for (i = 0; i < 32; e++, i++) {
        if (e->a != 0)
            Sprite_Remove(e);
    }
    gMotionEntryManager = 0;
}
