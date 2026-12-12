#ifndef GUARD_SCENE_ACTOR_STAGGER_H
#define GUARD_SCENE_ACTOR_STAGGER_H

#include "scene/motion/scene_actor_chase_shared.h"
#include "npc/manager/scene_actor_animation.h"

static inline void SceneActorStagger_Begin(struct ChaseActor *actor)
{
    SceneActorChase_SetMotionFlags(actor, 0x20);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, 3);
}

#endif
