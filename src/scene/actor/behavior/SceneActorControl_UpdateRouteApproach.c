#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
// confidence=low: follows the route probe, then selects a new route point outside link mode.

#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_turn.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "engine/engine.h"
#include "engine/ram.h"
u8 SceneActor_IsFacingNearbyTarget(struct ChaseActor *);
s32 Callback_InvokeActor(void *, void *);
u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);
void SceneActorPhase_SelectLinkedAnimation(void);
u32 NavMesh_ConsumeProbeEvent(void *);
u8 SceneActorBehavior_RequestDescriptorTurn(void *, void *, u32, u32, s32);
u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, u32, u32, s32);

void SceneActorMovement_ResolveRoutePosition(void *);
void SceneActorControl_UpdateRouteApproach(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *nav = &actor->group;
    s32 speed;
    u32 event;
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
    SceneActorTurn_ApplyActorDuration(actor);
    event = NavMesh_ConsumeProbeEvent(nav->route);
    if (event) {
        if (SceneActorBehavior_RequestDescriptorTurn(actor, nav->route, 0x20, 0x20, speed)) {
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 6);
        }
    } else if (SceneActorBehavior_AccelerateTowardDescriptor(actor, nav->route, 0x20, 0x20,
                                                             speed)) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 8);
        SceneActorChase_SetControl(actor, nav->routeChoiceControl, 0x13);
        if (!SceneActorChase_Test(gEngineFlags, 0x4800)) {
            SceneActorChase_ChooseRoute(actor);
            SceneActorMovement_ResolveRoutePosition(actor);
        }
        return;
    }
    actor->base.stateTimer++;
}
