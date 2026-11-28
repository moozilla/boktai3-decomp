#include "bosses/vanargand/sprite_trail.h"

s32 sub_081F2B70(struct SpriteTrailPool *pool)
{
    struct SpriteTrail *trail = pool->entries;
    s32 i;
    for (i = 0; i < 4; i++, trail++) {
        if ((pool->activeMask & (1 << i)) && trail->state == 0) {
            trail->state = 2;
            trail->entered = 1;
            trail->frame = 0;
        }
    }
}
