#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetCollisionOffset(struct ProjectileConfig *config, u16 x, u16 y, u16 z)
{
    config->offset.x = x;
    config->offset.y = y;
    config->offset.z = z;
}
