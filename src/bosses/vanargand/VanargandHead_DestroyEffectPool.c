#include "bosses/vanargand/sprite_trail.h"
#include "scene/collision/spatial_index.h"

u32 SpriteGroup_RemoveSlot(struct SpriteTrailPool *, struct SpriteTrail *, s32);

u32 VanargandHead_DestroyEffectPool(struct SpriteTrailPool *pool)
{
    struct SpriteTrail *trail = pool->entries;
    s32 i;
    for (i = 0; i < 4; i++, trail++) {
        if (pool->activeMask & (1 << i))
            SpriteGroup_RemoveSlot(pool, trail, i);
        SpatialIndex_RemoveEntry((void *)trail->passiveCollider);
    }
    return 0;
}
