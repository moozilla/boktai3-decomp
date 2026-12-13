#include "global.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
s32 Callback_InvokeActor(void *, void *);

void SceneActorState_DispatchControlOnlyPhase(struct ChaseActor *actor)
{
    Callback_InvokeActor(actor, actor->base.controlOnlyPhaseCallbacks[actor->base.phase]);
}
