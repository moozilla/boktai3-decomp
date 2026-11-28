#include "effects/particles/enemy_particle.h"

void EnemyAttackParticle_AddFlags(struct EnemyParticleParams *params, u32 flags)
{
    params->flags |= flags;
}
