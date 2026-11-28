#include "global.h"
#include "engine/ram.h"
struct E {
    u8 f[4];
    u8 a;
    u8 g[0x178 - 5];
};
void Sprite_Remove(void *);
void ScaledShadow_Destroy(void *);
void Collider_Remove(void *);
void Hresvelgr_DestroyHomingShotPool(struct E *e)
{
    s32 i;
    e = (struct E *)((u8 *)e + 0x48);
    for (i = 0; i < 3; e++, i++) {
        if (e->a != 0) {
            Sprite_Remove(e);
            ScaledShadow_Destroy((u8 *)e + 0xec);
            Collider_Remove((u8 *)e + 0x3c);
        }
    }
    gEffectPoolManager = 0;
}
