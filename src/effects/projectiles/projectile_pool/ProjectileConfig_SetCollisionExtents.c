#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetCollisionExtents(struct ProjectileConfig *config, u16 x, u16 y, u16 z)
{
    config->bounds.x = x;
    config->bounds.y = y;
    config->bounds.z = z;
}
