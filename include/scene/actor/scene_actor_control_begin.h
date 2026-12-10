#ifndef GUARD_SCENE_ACTOR_CONTROL_BEGIN_H
#define GUARD_SCENE_ACTOR_CONTROL_BEGIN_H

#include "monsters/chase_actor.h"

/* Set the active control and initialize its step state. */
static inline void SceneActorControl_Install(struct RoomActor *actor,
                                            void (*control)(struct RoomActor *, s32), u32 kind)
{
    actor->field2B2 = 1;
    actor->stepDone = 0;
    actor->controlKind = kind;
    actor->target = control;
    actor->field2C8 = 0;
}

/* Consume the queued control after installing its replacement. */
static inline void SceneActorControl_ClearPending(struct RoomActor *actor, u32 *pendingFlags)
{
    {
        s32 mask = ~1;
        *pendingFlags &= mask;
    }
    actor->pendingControl = 0;
}

/* The actor runs control as phase kind from its next update. */
static inline void SceneActorControl_Begin(struct ChaseActor *actor, void *control, u32 kind)
{
    SceneActorControl_Install(&actor->base, control, kind);
    SceneActorControl_ClearPending(&actor->base, &actor->base.pendingControlFlags);
}

#endif
