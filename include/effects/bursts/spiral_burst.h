#ifndef GUARD_SPIRAL_BURST_H
#define GUARD_SPIRAL_BURST_H
#include "engine/engine.h"
#include "scene/collision/contact_collider.h"
#include "engine/video/sprite_drawable_api.h"

struct SpiralParticle {
    struct SpriteDrawable sprite;
    u8 angle, riseRate, riseDelay, animationFrame, angularSpeed, lifetime;
    u16 radius;
};

struct SpiralBurst {
    u8 task[0x18];
    void *source;
    struct ContactPosition origin;
    struct ContactCollider collider;
    struct SpiralParticle particles[8];
    const struct SpriteEffectTileResource *resource;
    u16 unk_1FC, duration, soundBase;
    u16 timer;
    void (*state)(struct SpiralBurst *);
};
static inline s32 SpiralBurst_ScaleOffset(s32 product)
{
    return product >= 0 ? product >> 12 : -((-product) >> 12);
}

#endif
