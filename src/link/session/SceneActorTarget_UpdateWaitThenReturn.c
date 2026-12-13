#include "scene/motion/scene_actor_chase.h"
#include "scene/collision/scene_actor_contact_entry.h"
#include "scene/actor/scene_actor_control_begin.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/actor/scene_actor_reset.h"
// state update: after 30 frames replaces the response and drops the target and after 60 frames enters state 0 and moves to the group destination (unrefe
s32 Callback_InvokeActor(void *, void *);
void SceneActorAttachment_ReplaceResponseSlot(void *, u32, u32, u32);
void SceneActorTarget_ClearTrackingTarget(struct ChaseActor *, struct SceneActorRegistryControl *);

// confidence=low: scene actor wait state: on entry clears mode flags; after 60 idle frames walks to the state5D4 destination.
void SceneActorTarget_UpdateWaitThenReturn(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        SceneActorContact_ResetEntry(actor);
    }
    if (((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) == 0) {
        if (actor->base.stateTimer == 30) {
            SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
            SceneActorTarget_ClearTrackingTarget(actor, &group->common.control);
        }
        if ((s32)actor->base.stateTimer > 60) {
            SceneActorTerrain_EnterState(actor, 0, 0, 7);
            SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
            group->destination->pad = 1;
            if (!Chase_TryRoute(actor, group->route, &actor->base.body.position,
                                group->destination)) {
                Callback_InvokeActor(actor, group->fallback);
            } else {
                struct SceneActorRegistryControl *control = &group->common.control;
                u32 mask = 0x200000;
                if (actor->base.behaviorFlags & mask) {
                    SceneActorChase_AndWordFlags(&actor->base.statusFlags, ~0x1000000);
                    {
                        u16 k1 = 0x200;
                        actor->base.motionFlags &= ~k1;
                    }
                    control->mode = 0;
                    control->targetId = 0;
                    control->timer = 0;
                }
            }
        } else {
            actor->base.stateTimer++;
        }
    }
}
