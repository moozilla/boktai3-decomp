#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "scene/collision/contact_position.h"
#include "effects/particles/impact_burst.h"
extern s16 gUnk_086149C4[];
void ImpactBurst_Create(int, void *, struct AnimatedParticleConfig *);
static inline int scale(int a, int b)
{
    int v = a * 40;
    v *= b;
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}
void ImpactBurst_EmitOffset(struct ContactPosition *pos, int unused, int type, int flags, int speed,
                            int horizontal, int start, int decay)
{
    struct AnimatedParticleConfig config;
    struct ContactPosition spawn;
    const u8 *sample;
    config.type = type;
    config.flags = flags;
    config.speed = speed;
    config.vertical = 0;
    config.verticalRange = 0;
    config.horizontal = horizontal;
    config.horizontalRange = 0;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    sample = (const u8 *)(gRandomIndex * 2 + RANDOM_TABLE_ADDR);
    config.yaw = *sample;
    config.yawRange = 0;
    config.pitchRange = 0;
    config.pitch = 0;
    config.verticalStart = start;
    config.verticalStartRange = 0;
    config.verticalDecay = decay;
    config.verticalDecayRange = 0;
    config.horizontalStart = start;
    config.horizontalStartRange = 0;
    config.horizontalDecay = decay;
    config.horizontalDecayRange = 0;
    spawn.x = pos->x + scale(gUnk_086149C4[(config.yaw + 192) & 255], horizontal);
    spawn.y = pos->y;
    spawn.z = pos->z + scale(gUnk_086149C4[(config.yaw + 128) & 255], horizontal);
    ImpactBurst_Create(1, &spawn, &config);
}
