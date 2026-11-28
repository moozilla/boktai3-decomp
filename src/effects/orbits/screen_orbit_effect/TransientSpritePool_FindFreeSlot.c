#include "effects/orbits/transient_sprite_pool.h"

struct TemporarySpriteSlot *TransientSpritePool_FindFreeSlot(struct TemporarySpritePool *pool)
{
    struct TemporarySpriteSlot *slot = pool->slots;
    s32 i;

    for (i = 0; i < 16; i++, slot++) {
        if (!slot->active)
            return slot;
    }
    return NULL;
}
