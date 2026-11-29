#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetAppearance(struct ProjectileConfig *config, u32 graphicsId, u32 frame,
                                    u32 palette)
{
    config->graphicsId = graphicsId;
    config->frame = frame;
    config->palette = palette;
}
