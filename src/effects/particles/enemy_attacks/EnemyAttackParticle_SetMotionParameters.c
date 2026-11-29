#include "effects/particles/enemy_particle.h"

void EnemyAttackParticle_SetMotionParameters(struct EnemyParticleParams *params, u16 spriteFlags,
                                             u16 lifetime, u8 angle, u32 speed)
{
    params->spriteFlags = spriteFlags;
    params->lifetime = lifetime;
    params->angle = angle;
    params->speed = speed;
}
