#ifndef GUARD_SCENE_ACTOR_CONTROL_BEGIN_H
#define GUARD_SCENE_ACTOR_CONTROL_BEGIN_H

#include "monsters/chase_actor.h"

enum { SCENE_ACTOR_PENDING_CONTROL = 1 };

/* A queued activation already has the pending flag word from its readiness check. */
static inline void SceneActorControl_BeginWithPendingFlags(struct ChaseActor *actor, void *control,
                                                           u32 kind, u32 *pendingFlags)
{
    actor->base.field2B2 = 1;
    actor->base.stepDone = 0;
    actor->base.controlKind = kind;
    actor->base.target = control;
    actor->base.field2C8 = 0;
    if (pendingFlags) {
        *pendingFlags &= ~SCENE_ACTOR_PENDING_CONTROL;
    } else {
        u32 *flags = &actor->base.pendingControlFlags;
        s32 mask = ~SCENE_ACTOR_PENDING_CONTROL;
        *flags &= mask;
    }
    actor->base.pendingControl = 0;
}

/* Installs a control: the actor runs CONTROL as phase KIND from its next update. */
static inline void SceneActorControl_Begin(struct ChaseActor *actor, void *control, u32 kind)
{
    SceneActorControl_BeginWithPendingFlags(actor, control, kind, NULL);
}

#endif
