#include "effects/particles/enemy_particle.h"

void EnemyAttackParticle_SetUpdateCallback(struct EnemyParticleParams *params, void *callback)
{
    params->callback = callback;
}
