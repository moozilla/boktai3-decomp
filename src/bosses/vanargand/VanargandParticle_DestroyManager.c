#include "bosses/vanargand/sprite_particles.h"
#include "engine/ram.h"

void VanargandParticle_RemoveSlot(struct VanargandParticlePool *, struct VanargandParticle *, s32);

u32 VanargandParticle_DestroyManager(struct VanargandParticlePool *pool)
{
    struct VanargandParticle *particle = pool->entries;
    s32 i;
    for (i = 0; i < 32; i++, particle++) {
        if (pool->activeMask & (1 << i))
            VanargandParticle_RemoveSlot(pool, particle, i);
    }
    return gSpriteParticleManager = 0;
}
