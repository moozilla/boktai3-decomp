#include "bosses/vanargand/sprite_trail.h"

s32 SpriteTrail_InitializeEntry(struct SpriteTrailPool *, struct SpriteTrail *, s32);

u32 VanargandHead_InitEffectPool(struct SpriteTrailPool *pool)
{
    struct SpriteTrail *trail = pool->entries;
    s32 i;
    for (i = 0; i < 4; i++, trail++)
        SpriteTrail_InitializeEntry(pool, trail, i);
    return 0;
}
