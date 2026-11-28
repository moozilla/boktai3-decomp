#include "scene/motion/route_sprite_actor.h"
static inline u8 Occupied(u32 *mask, s32 index)
{
    if (*mask & (1 << index))
        return TRUE;
    return FALSE;
}
void RouteSpritePool_RequestFinishAll(void)
{
    struct RouteSpritePool *pool = gRouteSpritePool;
    s32 i;
    if (!pool) {
        pool = RouteSpritePool_Create();
        if (!pool)
            return;
    }
    for (i = 0; i < 4; i++) {
        struct RouteSpriteActor *slot = &pool->slots[i];
        if (Occupied(&pool->occupiedMask, i) && slot->state != 5) {
            slot->state = 5;
            slot->entered = 1;
        }
    }
}
