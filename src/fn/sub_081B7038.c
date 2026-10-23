#include "global.h"

struct E {
    u8 f[0x234];
};
struct A {
    u8 f[0x1c];
    u16 h;
    u8 g[6];
    struct E e[8];
};
void VanargandProjectile_Initialize(void *, void *, s32);

s32 VanargandProjectilePool_Init(struct A *p, u16 v)
{
    s32 i;
    struct E *e;
    p->h = v;
    e = p->e;
    for (i = 0; i <= 7; i++, e++) {
        VanargandProjectile_Initialize(p, e, i);
    }
    return 0;
}
