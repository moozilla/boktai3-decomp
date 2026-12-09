#include "global.h"
#include "bosses/vanargand/sprite_trail.h"

extern void *gVanargandTrailStateHandlers[];
void sub_08249244(struct SpriteTrailPool *, struct SpriteTrail *, s32, void *);

u32 SpriteGroup_UpdateSlots(struct SpriteTrailPool *pool)
{
    struct SpriteTrail *trail = pool->entries;
    s32 i;
    for (i = 0; i < 4; i++, trail++) {
        if (pool->activeMask & (1 << i))
            sub_08249244(pool, trail, i, gVanargandTrailStateHandlers[trail->state]);
    }
    return 0;
}
