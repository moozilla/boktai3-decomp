#include "global.h"
#include "bosses/ratatosk/ratatosk_particle.h"

void Sprite_Remove(void *);
void Ratatosk_ReleaseAnimatedParticle(struct RatatoskParticlePool *pool,
                                      struct RatatoskParticle *particle, u32 slot)
{
    pool->activeCount--;
    particle->sprite.flags |= 1;
    Sprite_Remove(&particle->sprite);
    pool->mask &= ~(1 << slot);
}
