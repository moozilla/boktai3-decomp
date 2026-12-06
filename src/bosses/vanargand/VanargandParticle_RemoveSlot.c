#include "bosses/vanargand/sprite_particles.h"
// Hides and removes a particle sprite and clears its active bit; called by UpdateManager and DestroyManager

void Sprite_Remove(void *);

void VanargandParticle_RemoveSlot(struct VanargandParticlePool *pool,
                                  struct VanargandParticle *particle, s32 index)
{
    particle->sprite.flags |= 1;
    Sprite_Remove(&particle->sprite);
    pool->activeMask &= ~(1 << index);
}
