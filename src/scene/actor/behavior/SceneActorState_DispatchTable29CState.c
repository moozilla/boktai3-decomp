#include "global.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

s32 Callback_InvokeActor(void *, void *);

void SceneActorState_DispatchScriptedCommand(struct ChaseActor *actor)
{
    Callback_InvokeActor(actor, actor->base.scriptedCallbacks[actor->base.behavior]);
}
