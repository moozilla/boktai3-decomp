#include "effects/particles/enemy_particle.h"
#include "engine/ram.h"

void EnemyAttackParticle_ReleaseSlot(struct EnemyParticlePool *, struct EnemyParticle *, s32);

u32 EnemyAttackParticle_DestroyPool(struct EnemyParticlePool *pool)
{
    struct EnemyParticle *particle = pool->slots;
    s32 i;

    for (i = 0; i < 16; i++, particle++) {
        if (pool->mask & (1 << i))
            EnemyAttackParticle_ReleaseSlot(pool, particle, i);
    }
    gEnemyParticlePool = 0;
    return 0;
}
