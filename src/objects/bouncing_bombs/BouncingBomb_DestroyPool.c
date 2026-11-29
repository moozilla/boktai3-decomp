#include "objects/bouncing_bombs/bouncing_object.h"
static inline u8 Occupied(struct BouncingPool *pool, s32 i)
{
    if (pool->used & (1 << i))
        return TRUE;
    return FALSE;
}

s32 BouncingBomb_DestroyPool(struct BouncingPool *pool)
{
    s32 i;

    for (i = 0; i < 12; i++) {
        if (Occupied(pool, i)) {
            Sprite_Remove(&pool->slots[i]);
            Shadow_Destroy(pool->slots[i].registration);
        }
    }
    gBouncingPool = NULL;
    return 0;
}
