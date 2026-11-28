#include "bosses/vanargand/sprite_trail.h"

struct SpriteTrail *MotionEffectPool_FindFreeEntry(struct SpriteTrailPool *pool, s32 *index)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        if (!(pool->activeMask & (1 << i))) {
            *index = i;
            return &pool->entries[i];
        }
    }
    return 0;
}
