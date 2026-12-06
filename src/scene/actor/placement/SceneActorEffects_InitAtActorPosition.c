#include "scene/actor/scene_actor_effects.h"

void SceneActorEffects_InitGroup(void *, struct ContactPosition *, u32, u32, u32);

void SceneActorEffects_InitAtActorPosition(struct ChaseActor *actor)
{
    SceneActorEffects_InitGroup(&((struct SceneActorEffectsView *)actor)->effect,
                                &actor->base.body.position, 0, 0, 0);
}
