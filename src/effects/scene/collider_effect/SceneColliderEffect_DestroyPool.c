#include "global.h"
#include "engine/ram.h"

void Sprite_Remove(void *);

static inline u8 Tst(u32 *m, s32 i)
{
    if (*m & (1 << i))
        return TRUE;
    return FALSE;
}

struct ColliderEffectPool {
    u8 unknown0[0x38];
    u32 used;
    struct {
        u8 unknown0[0xa4];
    } slots[4];
};

u32 SceneColliderEffect_DestroyPool(struct ColliderEffectPool *pool)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        if (Tst(&pool->used, i))
            Sprite_Remove(&pool->slots[i]);
    }
    gColliderEffectPool = 0;
    return 0;
}
