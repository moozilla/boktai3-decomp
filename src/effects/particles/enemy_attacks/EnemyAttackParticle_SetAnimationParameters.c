#include "effects/particles/enemy_particle.h"

void EnemyAttackParticle_SetAnimationParameters(struct EnemyParticleParams *params, u32 script,
                                                u32 sequence, u8 mode)
{
    params->script = script;
    params->sequence = sequence;
    params->mode = mode;
}
