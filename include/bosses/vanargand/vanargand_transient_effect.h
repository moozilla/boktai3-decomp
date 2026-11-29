#ifndef GUARD_VANARGAND_TRANSIENT_EFFECT_H
#define GUARD_VANARGAND_TRANSIENT_EFFECT_H

#include "global.h"
#include "effects/bursts/fragment_effect_sprite_layout.h"

/* A short one-sprite effect task: the frame advances with the timer until it kills itself. */
struct VanargandTransientEffect {
    u8 task[0x18];
    struct FragmentEffectSprite sprite;
    u8 animation[0x1c];
    u16 variant;
    u16 timer;
};

#endif
