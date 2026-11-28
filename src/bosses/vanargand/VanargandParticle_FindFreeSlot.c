#include "bosses/vanargand/sprite_particles.h"

struct VanargandParticle *VanargandParticle_FindFreeSlot(struct VanargandParticlePool *pool,
                                                         s32 *slot)
{
    struct VanargandParticle *particle = pool->entries;
    s32 i;
    for (i = 0; i < 32; i++, particle++) {
        if (!(pool->activeMask & (1 << i))) {
            *slot = i;
            return particle;
        }
    }
    return 0;
}
