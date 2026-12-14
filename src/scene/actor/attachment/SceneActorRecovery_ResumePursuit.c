#include "scene/actor/scene_actor_status.h"
#include "scene/collision/scene_actor_delayed_response.h"
#include "scene/actor/scene_actor_reaction.h"

void SceneActorRecovery_ResumePursuit(struct ChaseActor *object)
{
    struct ChaseActor *actor = object;
    struct SceneActorChaseGroup *group = &actor->group;

    ActorStatus_ReleaseContact(actor);
    actor->base.animationDurationScale = 64;
    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    SceneActorChase_SetControl(actor, SceneActorReaction_RestoreAfterDelay, 14);
    SceneActorChase_SetState(actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 1, 0);
    if (ActorStatus_MotionFlags(actor, 0x80)) {
        if (SceneActorChase_Arrive(object)) {
            SceneActorDelay_Prepare(&group->response, group->common.gate.control, 12, 60);
            SceneActorChase_GroupClearFlags(group, 4);
        }
    } else {
        group->destination->pad = 1;
        if (!SceneActorChase_TryRoute(actor, group->route, &actor->base.body.position,
                                      group->destination)) {
            Callback_InvokeActor(actor, group->fallback);
            return;
        }
        SceneActorDelay_Prepare(&group->response, actor->base.onAlternateEntry, 7, 60);
        {
            struct SceneActorRegistryControl *control = &group->common.control;
            if (ActorStatus_BehaviorFlags(actor, 0x200000))
                ActorStatus_ClearInteraction(actor, control);
        }
    }
}
