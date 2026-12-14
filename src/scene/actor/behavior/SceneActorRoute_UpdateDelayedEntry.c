#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_control_begin.h"
#include "global.h"
#include "scene/actor/scene_actor_control_phase.h"
u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);
// confidence=low: restores saved control, then enters route behavior two after sixty ticks.
void SceneActorRoute_UpdateDelayedEntry(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    if ((s32)actor->base.stateTimer > 59)
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 2);
    else
        actor->base.stateTimer++;
}
