#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "effects/orbits/transient_sprite_pool.h"

u32 TransientSpritePool_Destroy(struct TemporarySpritePool *pool)
{
    struct TemporarySpriteSlot *slot = pool->slots;
    s32 i;

    for (i = 0; i < 16; i++, slot++) {
        if (slot->sprite.unknown4[0])
            Sprite_Remove(&slot->sprite);
    }
    gTransientSpritePool = NULL;
    return 0;
}
