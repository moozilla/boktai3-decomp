#include "scene/actor/scene_actor_effects.h"

s32 SceneActorEffects_InitGroup(void *, struct ContactPosition *, s32, s32, s32);

void SceneActorEffects_InitAtActorPosition(struct ChaseActor *actor)
{
    SceneActorEffects_InitGroup(&actor->group.effectConfig, &actor->base.body.position, 0, 0, 0);
}
