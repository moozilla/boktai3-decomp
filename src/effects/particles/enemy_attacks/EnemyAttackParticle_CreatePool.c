#include "effects/particles/enemy_particle.h"

s32 EnemyAttackParticle_InitPool(void *);
void EnemyAttackParticle_UpdatePool(void *);
void EnemyAttackParticle_DestroyPool(void *);

void *EnemyAttackParticle_CreatePool(void)
{
    struct EnemyParticlePool *pool = Task_Create(8, sizeof(*pool));

    if (pool) {
        Task_SetCallbacks(pool, EnemyAttackParticle_UpdatePool, EnemyAttackParticle_DestroyPool);
        if (EnemyAttackParticle_InitPool(pool) < 0) {
            Task_Kill(pool);
            return 0;
        }
    }
    return pool;
}
