#include "effects/particles/enemy_particle.h"
#include "engine/ram.h"

void SceneOverlayEntry_Init(struct EnemyParticlePool *, struct EnemyParticle *, s32);

u32 EnemyAttackParticle_InitPool(struct EnemyParticlePool *pool)
{
    struct EnemyParticle *particle;
    s32 i;

    gEnemyParticlePool = pool;
    pool->mask = 0;
    particle = pool->slots;
    for (i = 0; i < 16; i++, particle++)
        SceneOverlayEntry_Init(pool, particle, i);
    return 0;
}
