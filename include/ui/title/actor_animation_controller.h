#ifndef GUARD_ACTOR_ANIMATION_CONTROLLER_H
#define GUARD_ACTOR_ANIMATION_CONTROLLER_H

#include "engine/task.h"
#include "engine/video/display_sequence.h"
#include "engine/video/sprite.h"
#include "scene/actor/scene_actor_components.h"

/* Sprite and playback views the monsters share (Ghost afterimages, Skeleton chase).
 * Title-tutorial Otenko, which used to live here, is in ui/title/tutorial_otenko.h. */

struct ActorSprite {
    u32 flags;
    u8 unk04[3];
    u8 priority;
    s8 scaleX, scaleY;
    u8 unk0A[6];
    u16 frame;
    u8 unk12[10];
    s16 x;
    s16 y; /* rotating-effect callers reinterpret this as a u16 "angle" via a local cast */
    s16 z;
};

/* Playback fields used by the Ghost afterimage. */
struct ActorAnim {
    const u16 *data;
    u8 flags, count, factor, rate;
    u16 frame, unused, scale, timer;
};

#endif /* GUARD_ACTOR_ANIMATION_CONTROLLER_H */
