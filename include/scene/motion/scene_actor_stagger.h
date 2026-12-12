#ifndef GUARD_SCENE_ACTOR_STAGGER_H
#define GUARD_SCENE_ACTOR_STAGGER_H

#include "effects/particles/spark_particle_spawn.h"
#include "engine/math/random.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "npc/manager/scene_actor_animation.h"
#include "scene/actor/scene_actor_status.h"

static inline void SceneActorStagger_Begin(struct ChaseActor *actor)
{
    SceneActorChase_SetMotionFlags(actor, 0x20);
    SceneActorAnimation_SelectDirectionalEntry(&actor->base, 3);
}

static inline void SceneActorStagger_SpawnSparks(struct ChaseActor *actor)
{
    struct ContactPosition range;

    range.x = 60;
    range.y = 60;
    range.z = 40;
    SparkParticle_Spawn(&actor->base.body.position, (Random_NextSample() & 3) + 1, &range,
                        actor->base.body.direction + 128, 10, 6, 2, 2);
}

static inline void SceneActorStagger_UpdateSparks(struct ChaseActor *actor, s32 frame)
{
    if (Mod(frame, 12) == 0 && SceneActorChase_QueryMotionFlags(actor, 8))
        SceneActorStagger_SpawnSparks(actor);
}

static inline void SceneActorStagger_Finish(struct ChaseActor *actor)
{
    actor->base.stepDone = 1;
    ActorStatus_ClearMotionFlags(actor, 0x20);
    SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x80);
}

#endif
