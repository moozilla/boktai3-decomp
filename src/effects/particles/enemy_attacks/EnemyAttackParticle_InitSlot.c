#include "effects/particles/enemy_particle.h"
#include "scene/terrain/terrain_overlay.h"

void EnemyAttackParticle_InitParameters(struct EnemyParticleParams *);
void Sprite_InitUnlinked(void *, void *, s32);

void EnemyAttackParticle_InitSlot(struct EnemyParticlePool *pool, struct EnemyParticle *particle,
                            s32 slot)
{
    struct EnemyParticleParams *params = &particle->params;
    void *graphics;

    EnemyAttackParticle_InitParameters(params);
    particle->timer = 0;
    ZeroFill8(&particle->velocity);
    graphics = particle->graphics;
    AnimData_Load(graphics, params->resource);
    Sprite_InitUnlinked(&particle->sprite, graphics, 1);
}
