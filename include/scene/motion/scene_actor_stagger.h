#ifndef GUARD_SCENE_ACTOR_STAGGER_H
#define GUARD_SCENE_ACTOR_STAGGER_H

#include "scene/motion/scene_actor_chase_shared.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_status.h"

static inline void SceneActorStagger_Begin(struct ChaseActor *actor)
{
    SceneActorChase_SetMotionFlags(actor, 0x20);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, 3);
}

static inline void SceneActorStagger_Finish(struct ChaseActor *actor)
{
    actor->base.stepDone = 1;
    ActorStatus_ClearMotionFlags(actor, 0x20);
    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x80);
}

#endif
