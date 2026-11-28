#include "effects/particles/enemy_particle.h"

void EnemyAttackParticle_SetGraphicsParameters(struct EnemyParticleParams *params, u32 resource,
                                               u32 frame, s32 bank)
{
    params->resource = resource;
    params->frame = frame;
    params->bank = bank;
}
