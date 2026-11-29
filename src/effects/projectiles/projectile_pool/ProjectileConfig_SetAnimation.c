#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetAnimation(struct ProjectileConfig *config, u32 script, u32 sequence,
                                   u32 variants)
{
    config->script = script;
    config->sequence = sequence;
    config->variants = variants;
}
