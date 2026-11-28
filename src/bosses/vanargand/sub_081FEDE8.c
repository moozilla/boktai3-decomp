#include "bosses/vanargand/sprite_particles.h"

void Sprite_Remove(void *);

void sub_081FEDE8(struct VanargandParticlePool *pool, struct VanargandParticle *particle, s32 index)
{
    particle->sprite.flags |= 1;
    Sprite_Remove(&particle->sprite);
    pool->activeMask &= ~(1 << index);
}
