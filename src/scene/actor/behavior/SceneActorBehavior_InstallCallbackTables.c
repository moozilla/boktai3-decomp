#include "global.h"
#include "scene/actor/scene_actor_reset.h"
extern void *gSceneActorCallbacks27C[];
extern void *gSceneActorCallbacks280[];
extern void *gSceneActorCallbacks284[];
extern void *gSceneActorCallbacks288[];
extern void *gSceneActorCallbacks28C[];
extern void *gSceneActorCallbacks290[];
extern void *gSceneActorCallbacks294[];
extern void *gSceneActorCallbacks298[];
extern void *gSceneActorCallbacks29C[];
extern void *gSceneActorCallbacks2A0[];
void SceneActorBehavior_InstallCallbackTables(struct ChaseActor *actor)
{
    actor->base.stateCallbacks = gSceneActorCallbacks27C;
    actor->base.callbacks280 = gSceneActorCallbacks280;
    actor->base.callbacks284 = gSceneActorCallbacks284;
    actor->base.alternateBehaviorCallbacks = gSceneActorCallbacks288;
    actor->base.behaviorCallbacks = gSceneActorCallbacks28C;
    actor->base.callbacks290 = gSceneActorCallbacks290;
    actor->base.callbacks294 = gSceneActorCallbacks294;
    actor->base.phaseCallbacks = gSceneActorCallbacks298;
    actor->base.callbacks29C = gSceneActorCallbacks29C;
    actor->base.callbacks2A0 = gSceneActorCallbacks2A0;
}
