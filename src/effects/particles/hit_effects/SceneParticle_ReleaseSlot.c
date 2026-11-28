#include "effects/particles/scene_particle_pool.h"
void SceneParticle_ReleaseSlot(struct SceneParticlePool *pool, struct SceneParticleSlot *slot)
{
    s32 index;

    Effect_Remove(&pool->effects[slot->index]);
    slot->state = 0;
    index = slot->index;
    pool->used &= ~(1 << index);
    Memory_Clear(slot, sizeof(*slot));
    slot->index = -1;
}
