#ifndef GUARD_SCENE_ACTOR_CONTROL_BEGIN_H
#define GUARD_SCENE_ACTOR_CONTROL_BEGIN_H

#include "monsters/chase_actor.h"

/* Installs a control: the actor runs CONTROL as phase KIND from its next update. */
static inline void SceneActorControl_Begin(struct ChaseActor *actor, void *control, u32 kind)
{
    actor->base.field2B2 = 1;
    actor->base.stepDone = 0;
    actor->base.controlKind = kind;
    actor->base.target = control;
    actor->base.field2C8 = 0;
    {
        u32 *flags = &actor->base.pendingControlFlags;
        s32 mask = ~1;
        *flags &= mask;
    }
    actor->base.pendingControl = 0;
}

#endif
