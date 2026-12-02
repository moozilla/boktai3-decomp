#ifndef GUARD_IMPACT_BURST_H
#define GUARD_IMPACT_BURST_H

#include "global.h"

/* AnimatedParticleConfig.flags */
#define IMPACT_BURST_EVEN_PHASE_ONLY 1
#define IMPACT_BURST_SCREEN_SPACE 2

enum ImpactBurstSpriteType {
    IMPACT_BURST_ALTERNATE_SPRITE = 5,
    IMPACT_BURST_ALTERNATE_SPRITE_RECOLORED = 6,
    IMPACT_BURST_ALTERNATE_SPRITE_DIFFERENT_SEQUENCE = 7,
};

#define IMPACT_BURST_ALTERNATE_SPRITE_RESOURCE 0x61F9
#define IMPACT_BURST_ALTERNATE_SPRITE_PALETTE 0x29F
#define IMPACT_BURST_ALTERNATE_SPRITE_RECOLOR_PALETTE 0x2A7
#define IMPACT_BURST_ALTERNATE_SEQUENCE_PALETTE 0x2A6
#define IMPACT_BURST_OFFSET_SCALE 40

struct AnimatedParticleConfig {
    u16 type, flags, unused, speed;
    s16 vertical, verticalRange, horizontal, horizontalRange;
    u16 pitch, pitchRange, yaw, yawRange;
    u16 verticalStart, verticalStartRange, verticalDecay, verticalDecayRange;
    u16 horizontalStart, horizontalStartRange, horizontalDecay, horizontalDecayRange;
};

typedef char AnimatedParticleConfigSizeCheck[sizeof(struct AnimatedParticleConfig) == 0x28 ? 1 : -1];

#endif
