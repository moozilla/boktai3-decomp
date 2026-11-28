#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/transient_sprite_pool.h"

s32 TemporarySpritePool_Update(struct TemporarySpritePool *pool)
{
    struct TemporarySpriteSlot *slot = pool->slots;
    s32 i;

    for (i = 0; i < 16; i++, slot++) {
        if (slot->active && --slot->lifetime <= 0) {
            Sprite_Remove(&slot->sprite);
            slot->active = 0;
        }
    }
    return 0;
}
