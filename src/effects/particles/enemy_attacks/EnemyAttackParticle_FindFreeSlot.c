#include "effects/particles/enemy_particle.h"

struct EnemyParticle *EnemyAttackParticle_FindFreeSlot(struct EnemyParticlePool *pool, s32 *slot)
{
    struct EnemyParticle *particle = pool->slots;
    s32 i;

    for (i = 0; i < 16; i++, particle++) {
        if (!(pool->mask & (1u << i))) {
            *slot = i;
            return particle;
        }
    }
    return 0;
}
