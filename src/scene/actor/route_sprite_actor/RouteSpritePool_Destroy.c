#include "scene/motion/route_sprite_actor.h"

static inline u8 RouteSpritePool_IsSlotOccupied(const struct RouteSpritePool *pool, s32 index)
{
    if (pool->occupiedMask & (1 << index))
        return TRUE;
    return FALSE;
}

s32 RouteSpritePool_Destroy(struct RouteSpritePool *pool)
{
    s32 i = 0;
    struct RouteSpriteActor *slot = pool->slots;
    for (; i < 4; slot++, i++) {
        if (RouteSpritePool_IsSlotOccupied(pool, i)) {
            if (slot->sprite.unknown4[0])
                Sprite_Remove(&slot->sprite);
            if (slot->shadowAbsent == 0)
                ScaledShadow_Destroy(slot->shadow);
        }
    }
    RouteSpritePool_SetSingleton(NULL);
    return 0;
}
