#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "global.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_status.h"
#include "engine/word_flags.h"

// confidence=low: preserves the existing tentative reaction-state interpretation.

// confidence=low: target contact flags enable a delayed return to route behavior.
u8 SceneActorReaction_BeginTargetRecovery(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (!ActorStatus_BehaviorFlags(actor, 0x400000) ||
        !ActorStatus_BehaviorFlags(actor, 0x200000) ||
        !SceneActorChase_TrackingFlags(&actor->base.tracking, 1))
        return 0;
    SceneActorChase_SetActorFlags(actor, 0x100);
    actor->base.animationDurationScale = 64;
    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
    SceneActorChase_SetActorFlags(actor, 0x10);
    SceneActorDelay_Prepare(&group->response, actor->base.onStanding, 9, 30);
    Chase_SnapToRoute(group->destination, &group->homeRoute);
    group->destination->pad = 1;
    actor->base.animationDurationScale = 64;
    actor->group.common.gate.flags = 0;
    actor->group.common.gate.counter = 0;
    SceneActorChase_ClearBits(&actor->base.motionFlags, 0x380);
    ActorStatus_ClearTrackingFlags(&actor->base.tracking, 0x18);
    {
        struct SceneActorRegistryControl *control = &actor->group.common.control;
        if (ActorStatus_BehaviorFlags(actor, 0x200000)) {
            SceneActorChase_ClearWordFlags(&actor->base.statusFlags, ROOM_ACTOR_STATUS_INTERACTING);
            SceneActorChase_ClearBits(&actor->base.motionFlags, 0x200);
            control->mode = 0;
            control->targetId = 0;
            control->timer = 0;
        }
    }
    SceneActorChase_ClearBits(&actor->base.motionFlags, 0x400);
    actor->group.turn.turnsRemaining = 0xff;
    SceneActorChase_ClearBits(&actor->base.motionFlags, 0x1000);
    return 1;
}
