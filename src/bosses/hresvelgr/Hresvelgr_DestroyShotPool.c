#include "global.h"
#include "engine/ram.h"
struct E {
    u8 f[4];
    u8 a;
    u8 g[0x90 - 5];
};
struct Pool {
    u8 f[0x48];
    struct E e[32];
};
void Sprite_Remove(void *);
void Collider_Remove(void *);

s32 Hresvelgr_DestroyShotPool(struct Pool *pool)
{
    s32 i;
    struct E *e = pool->e;
    for (i = 0; i < 32; e++, i++) {
        if (e->a != 0) {
            Sprite_Remove(e);
            Collider_Remove((u8 *)e + 0x2c);
        }
    }
    gDirectionBurstEmitter = 0;
    return 0;
}
