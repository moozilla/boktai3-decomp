#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetUpdateCallback(struct ProjectileConfig *config,
                                        ProjectileSlotUpdate callback)
{
    config->callback = callback;
}
