#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "global.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/actor/scene_actor_control_motion.h"
u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);
s32 NavMesh_ConsumeProbeEvent(void *);
u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, u32, u32, u32);
u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, u32, u32, u32);
// confidence=low: chooses idle or turn behavior after advancing a route descriptor.

void SceneActorRoute_UpdateAdvancePhase(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    s32 speed, event;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    SceneActorAnimation_SelectDirectionalEntry(actor, 1);
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    SceneActorTurn_ApplyActorDuration(actor);

    event = NavMesh_ConsumeProbeEvent(group->route);
    if (!event) {
        if (SceneActorBehavior_AccelerateTowardDescriptor(actor, group->route, 32, 32, speed)) {
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 0);
            return;
        }
    } else {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, group->route, 32, 32, speed))
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 6);
    }
    actor->base.stateTimer++;
}
