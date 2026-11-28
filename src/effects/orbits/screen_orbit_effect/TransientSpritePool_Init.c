#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/video/sprite_pool.h"
#include "effects/orbits/transient_sprite_pool.h"

s32 TransientSpritePool_Init(struct TemporarySpritePool *pool)
{
    struct TemporarySpriteSlot *slot;
    s32 i;

    gTransientSpritePool = (u8 *)pool;
    slot = pool->slots;
    for (i = 0; i < 16; i++, slot++) {
        AnimData_Load(&slot->graphics, 0xDA6D);
        Sprite_InitUnlinked(&slot->sprite, &slot->graphics, 0);
    }
    return 0;
}
