#include "effects/particles/enemy_particle.h"

void EnemyAttackParticle_SetMotionParameters(struct EnemyParticleParams *, u16, u16, u8, u32);
void EnemyAttackParticle_SetGraphicsParameters(struct EnemyParticleParams *, u32, u32, s32);
void EnemyAttackParticle_SetAnimationParameters(struct EnemyParticleParams *, u32, u32, u8);
void EnemyAttackParticle_SetUpdateCallback(struct EnemyParticleParams *, void *);
void EnemyAttackParticle_SetVerticalMotion(struct EnemyParticleParams *, s32, s32);
void EnemyAttackParticle_UpdateLifetime(void);

void EnemyAttackParticle_InitParameters(struct EnemyParticleParams *params)
{
    Memory_Clear(params, sizeof(*params));
    EnemyAttackParticle_SetMotionParameters(params, 0, 60, 0, 0);
    EnemyAttackParticle_SetGraphicsParameters(params, 0x848F, 0, -1);
    EnemyAttackParticle_SetAnimationParameters(params, 0, 0, 0);
    EnemyAttackParticle_SetUpdateCallback(params, EnemyAttackParticle_UpdateLifetime);
    EnemyAttackParticle_SetVerticalMotion(params, 0, 0);
    params->flags = 0;
}
