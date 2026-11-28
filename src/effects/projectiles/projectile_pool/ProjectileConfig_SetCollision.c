#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetCollision(struct ProjectileConfig *config, u32 rewardFlags,
                                   u32 attackFlags, u32 power, u32 knockback, u32 immunity)
{
    config->rewardFlags = rewardFlags;
    config->attackFlags = attackFlags;
    config->power = power;
    config->knockback = knockback;
    config->immunity = immunity;
}
