#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetMovement(struct ProjectileConfig *config, u32 movement, u32 duration,
                                  u32 angle, u32 speed)
{
    config->movement = movement;
    config->duration = duration;
    config->angle = angle;
    config->speed = speed;
}
