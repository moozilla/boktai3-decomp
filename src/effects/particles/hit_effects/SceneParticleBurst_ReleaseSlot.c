#include "effects/particles/scene_particle_burst.h"
void SceneParticleBurst_ReleaseSlot(struct SceneParticleBurstPool *pool,
                                    struct SceneParticleBurstSlot *slot)
{
    s32 index;

    Effect_Remove(&pool->effects[slot->index]);
    slot->state = 0;
    index = slot->index;
    pool->used &= ~(1 << index);
    Memory_Clear(slot, sizeof(*slot));
    slot->index = -1;
}
