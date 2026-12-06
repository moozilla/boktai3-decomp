#include "bosses/vanargand/sprite_particles.h"
#include "engine/ram.h"
// Called by VanargandParticle_CreateManager: registers the global pool; clears the mask and initializes 32 entries

void SpritePool_InitEntry(struct VanargandParticlePool *, struct VanargandParticle *, s32);

u32 VanargandParticle_InitManager(struct VanargandParticlePool *pool)
{
    struct VanargandParticle *particle;
    s32 i;
    gSpriteParticleManager = (u32)pool;
    pool->activeMask = 0;
    particle = pool->entries;
    for (i = 0; i < 32; i++, particle++)
        SpritePool_InitEntry(pool, particle, i);
    return 0;
}
