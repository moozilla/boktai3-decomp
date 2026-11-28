#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetVerticalMotion(struct ProjectileConfig *config, u32 gravity, u32 velocity)
{
    config->gravity = gravity;
    config->velocity = velocity;
}
