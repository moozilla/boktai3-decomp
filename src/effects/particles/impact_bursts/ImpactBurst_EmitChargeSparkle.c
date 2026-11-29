#include "global.h"
#include "effects/particles/impact_burst.h"
void ImpactBurst_Create(u32, u32, struct AnimatedParticleConfig *);
void ImpactBurst_EmitChargeSparkle(u32 count, u32 type, u32 flags, u32 speed,
                                   struct ContactPosition *position)
{
    struct AnimatedParticleConfig config;

    config.type = type;
    config.flags = flags;
    config.speed = speed;
    config.vertical = 12;
    config.verticalRange = 12;
    config.horizontal = 4;
    config.horizontalRange = 4;
    config.pitch = 60;
    config.pitchRange = 8;
    config.yaw = 0;
    config.yawRange = 255;
    config.verticalStart = 255;
    config.verticalStartRange = 0;
    config.verticalDecay = 255;
    config.verticalDecayRange = 0;
    config.horizontalStart = 255;
    config.horizontalStartRange = 0;
    config.horizontalDecay = 255;
    config.horizontalDecayRange = 0;
    ImpactBurst_Create(count, position, &config);
}
