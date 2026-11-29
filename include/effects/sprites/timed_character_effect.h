#ifndef GUARD_TIMED_CHARACTER_EFFECT_H
#define GUARD_TIMED_CHARACTER_EFFECT_H

#include "global.h"
#include "engine/task.h"
#include "scene/collision/contact_position.h"

/* Provisional identity: a moving sprite task that plays an impact animation. */
struct TimedSpriteEffect {
    struct Task task;
    u8 sprite[0xB4 - sizeof(struct Task)];
    struct ContactPosition velocity;
    u32 phase;
    u16 direction, timer;
};

typedef char TimedSpriteEffectSizeCheck[sizeof(struct TimedSpriteEffect) == 0xC4 ? 1 : -1];

#endif
