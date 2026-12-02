#include "effects/particles/enemy_particle.h"
#include "engine/ram.h"

void EnemyAttackParticle_InitSlot(struct EnemyParticlePool *, struct EnemyParticle *, s32);

u32 EnemyAttackParticle_InitPool(struct EnemyParticlePool *pool)
{
    struct EnemyParticle *particle;
    s32 i;

    gEnemyParticlePool = pool;
    pool->mask = 0;
    particle = pool->slots;
    for (i = 0; i < 16; i++, particle++)
        EnemyAttackParticle_InitSlot(pool, particle, i);
    return 0;
}
