#ifndef GUARD_SCENE_ACTOR_DISPLACEMENT_H
#define GUARD_SCENE_ACTOR_DISPLACEMENT_H

#include "link/session/room_actor.h"

/* Ease one quarter of the remaining displacement toward the desired coordinate.
 * The caller commits both axes after clamping their steps. */
static inline s32 SceneActorDisplacement_Quarter(s32 value)
{
    return value >= 0 ? value >> 2 : -(-value >> 2);
}

static inline s32 SceneActorDisplacement_ReadAxis(s32 desired, s16 *current, s16 **field)
{
    s32 difference = desired - *current;
    *field = current;
    return SceneActorDisplacement_Quarter(difference);
}

/* Apply the same step to the actor's motion and its saved reaction position.
 * A gap smaller than four units on each axis rounds to a step of zero. */
static inline u8 SceneActorDisplacement_Step(struct RoomActor *actor)
{
    s32 x = SceneActorDisplacement_Quarter(actor->reactionStart.x - actor->reactionEnd.x);
    s32 z = SceneActorDisplacement_Quarter(actor->reactionStart.z - actor->reactionEnd.z);

    if (x > 200)
        x = 200;
    else if (x < -200)
        x = -200;
    if (z > 200)
        z = 200;
    else if (z < -200)
        z = -200;

    actor->body.motion.x += x;
    actor->body.motion.z += z;
    actor->reactionEnd.x += x;
    actor->reactionEnd.z += z;

    if (!x && !z)
        return 1;
    return 0;
}

#endif
