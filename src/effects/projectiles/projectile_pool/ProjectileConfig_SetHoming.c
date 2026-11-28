#include "effects/projectiles/projectile_pool.h"

void ProjectileConfig_SetHoming(struct ProjectileConfig *config, u16 frames, u32 bodyId,
                                u8 turnStep)
{
    config->homingFrames = frames;
    config->bodyId = bodyId;
    config->turnStep = turnStep;
}
