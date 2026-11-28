#include "effects/particles/enemy_particle.h"

void EnemyAttackParticle_SetVerticalMotion(struct EnemyParticleParams *params, s32 gravity,
                                           s32 verticalSpeed)
{
    params->gravity = gravity;
    params->verticalSpeed = verticalSpeed;
}
