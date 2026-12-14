#include "global.h"
#include "player/player.h"
#include "scene/motion/scene_actor_chase_reaction.h"
#include "scene/actor/scene_actor_reaction.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_chase_direct_arrival.h"

/* Re-arm the saved controller, then resume the delayed pursuit route. */
void SceneActorReaction_UpdateRouteReturn(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorControl_TakeStateEntry(actor)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        SceneActorChase_ClearWordFlags(&actor->base.behaviorFlags, 0x80);
        SceneActorChase_ClearMotionFlagComponent(actor, 0x200);
    }
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if ((u8)SceneActorReaction_BeginContactResponse(actor))
        return;
    if ((s32)actor->base.stateTimer > 60) {
        SceneActorChase_ClearFlagComponent(
            (struct SceneActorChaseFlags16 *)&group->common.gate.flags, 6);
        SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
        SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12,
                                group->common.gate.field41A);
        SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
        SceneActorChase_ArriveWithDirectFallback(actor);
        return;
    }
    actor->base.stateTimer++;
}
