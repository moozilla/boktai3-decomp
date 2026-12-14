#include "scene/actor/scene_actor_status.h"
#include "scene/actor/scene_actor_control_begin.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/actor/scene_actor_control_motion.h"
#include "debug.h"
#include "scene/collision/scene_actor_contact_response.h"
u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);
s32 NavMesh_ConsumeProbeEvent(void *);
u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, u32, u32, u32);
u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, u32, u32, u32);
// confidence=low: selects control behavior after a route descriptor completes.

void SceneActorMovement_ResolveRoutePosition(void *);
void SceneActorRoute_UpdateRouteCompletion(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    s32 speed, event;

    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        DEBUG_PRINT();
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if ((u8)SceneActorReaction_BeginContactResponse(actor))
        return;
    SceneActorAnimation_SelectDirectionalEntry(actor, 1);
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    SceneActorTurn_ApplyActorDuration(actor);
    {
        struct ChaseRouteProbe **descriptor = &group->route;
        event = NavMesh_ConsumeProbeEvent(*descriptor);
        if (event) {
            if (SceneActorBehavior_RequestDescriptorTurn(actor, *descriptor, 32, 32, speed)) {
                SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 6);
                SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
            }
        } else if (SceneActorBehavior_AccelerateTowardDescriptor(actor, *descriptor, 32, 32,
                                                                 speed)) {
            group->common.control.timer = 0;
            if (group->destination->pad != 0) {
                struct SceneActorRegistryControl *control;
                SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 2);
                SceneActorMovement_ResolveRoutePosition(actor);
                control = &group->common.control;
                {
                    u32 mask = 0x200000;
                    if (actor->base.behaviorFlags & mask)
                        ActorStatus_ClearInteraction(actor, control);
                }
                SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x90);
                actor->base.animationDurationScale = 64;
                Memory_Clear(group->destination, 8);
            } else {
                SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 5);
            }
            SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
            return;
        }
    }
    actor->base.stateTimer++;
}
