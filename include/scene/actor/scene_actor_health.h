#ifndef GUARD_SCENE_ACTOR_HEALTH_H
#define GUARD_SCENE_ACTOR_HEALTH_H

#include "scene/motion/scene_actor_chase_types.h"

static inline void SceneActorHealth_Set(struct ChaseActor *actor, s16 health)
{
    if (health <= 0)
        health = 0;
    actor->base.health = health;
}

#endif
