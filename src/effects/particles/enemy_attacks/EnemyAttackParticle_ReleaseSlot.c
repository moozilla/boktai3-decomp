#include "effects/particles/enemy_particle.h"

void EnemyAttackParticle_ReleaseSlot(struct EnemyParticlePool *pool, struct EnemyParticle *particle,
                                     u32 slot)
{
    particle->sprite.flags |= 1;
    Sprite_Remove(&particle->sprite);
    pool->mask &= ~(1 << slot);
}
