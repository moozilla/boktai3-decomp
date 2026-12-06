#include "bosses/vanargand/sprite_trail.h"
// Moves every active pool entry still in state 0 to state 2 and restarts its frame counter

s32 SpriteTrail_ExpireIdleEntries(struct SpriteTrailPool *pool)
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
