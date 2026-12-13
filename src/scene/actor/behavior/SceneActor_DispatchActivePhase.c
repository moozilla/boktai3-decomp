#include "global.h"
#include "scene/actor/scene_actor_reset.h"
s32 SceneActorReaction_DispatchPendingCommands(struct ChaseActor *);
void SceneActorState_DispatchScriptedPhase(struct ChaseActor *actor)
{
    if ((u8)SceneActorReaction_DispatchPendingCommands(actor))
        Callback_InvokeActor(actor, actor->base.scriptedPhaseCallbacks[actor->base.phase]);
}
