#include "effects/particles/enemy_particle.h"

void EnemyAttackParticle_SetUpdateCallback(struct EnemyParticleParams *params,
                                           EnemyParticleCallback callback)
{
    params->callback = callback;
}
