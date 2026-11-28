#ifndef GUARD_BOSSES_VANARGAND_TIMED_SPRITE_H
#define GUARD_BOSSES_VANARGAND_TIMED_SPRITE_H

#include "engine/video/sprite.h"
#include "engine/task.h"

struct TimedSprite {
    struct Task task;
    struct DisplaySequenceSprite sprite;
    struct SpriteRenderResource resource;
    u16 age;
    u8 unknown62[2];
    s32 sinkSpeed;
};

#endif
