#include "scene/collision/contact_swarm.h"
#include "bosses/count/facing_flips.h"
void CountBats_SetDirectionalSequence(struct ContactSwarm *pool, struct ContactSwarmSlot *slot,
                                      u32 index)
{
    u32 quadrant = ((slot->direction + 96) >> 6) & 3;
    u8 flipX;
    u8 flipY;

    Count_GetFacingFlips(quadrant, &flipX, &flipY);
    Anim_SetSequence(&slot->display.animation.sequence, pool->sequenceResource, (u16)index, flipX,
                     flipY);
}
