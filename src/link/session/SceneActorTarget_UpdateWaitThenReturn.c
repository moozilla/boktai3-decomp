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

#define GROUP_FIELD(g, off, T) (*(T *)((u8 *)(g) + (off)))

static inline u8 MoveTo(struct ChaseActor *actor, struct SceneActorChaseGroup *group, u32 blocked)
{
    void *shape = group->route;
    struct ContactPosition *position = &actor->base.body.position;
    void *destination = GROUP_FIELD(group, blocked, void *);
    if (Nav_IsPositionInMesh(shape, position, destination)) {
        s32 result = Terrain_ApplyBlocked(shape, position, destination);
        if (result) {
            if (result != 2)
                Memory_Clear(&actor->base.body.motion, 8);
            return 1;
        }
    }
    actor->base.motionFlags &= ~blocked;
    return 0;
}

// confidence=low: scene actor wait state: on entry clears mode flags; after 60 idle frames walks to the state5D4 destination.
void SceneActorTarget_UpdateWaitThenReturn(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorControl_Begin(actor, actor->base.onStanding, 0, 0);
        SceneActorContact_ResetEntry(actor);
    }
    if (((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) == 0) {
        if (actor->base.counter2AC == 30) {
            SceneActorAttachment_ReplaceResponseSlot(actor, 0, 2, actor->base.category);
            SceneActorTarget_ClearTrackingTarget(actor, &group->common.control);
        }
        if ((s32)actor->base.counter2AC > 60) {
            u32 bit;
            SceneActorTerrain_EnterState(actor, 0, 0, 7);
            SceneActorControl_Begin(actor, actor->base.onAlternateEntry, 1, 0);
            // The loop around this assignment doubles bit's use weight in
            // global allocation, which gives it r8 ahead of group (rasolve).
            do {
                bit = 0x200;
            } while (0);
            group->destination->pad = 1;
            if (!MoveTo(actor, group, bit)) {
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
            actor->base.counter2AC++;
        }
    }
}
