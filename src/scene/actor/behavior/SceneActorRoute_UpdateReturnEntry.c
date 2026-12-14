#include "scene/actor/scene_actor_control_begin.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/scene_actor_contact_response.h"
#include "global.h"
#include "scene/actor/scene_actor_control_phase.h"
u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);
// confidence=low: selects a route return phase from motion and route flags.

void SceneActorRoute_UpdateReturnEntry(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered))
        SceneActorChase_SetControl(actor, actor->base.onEntry, 2);
    if ((u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque))
        return;
    if (SceneActorReaction_BeginContactResponse(actor))
        return;
    if (actor->base.stepDone) {
        u16 flags = SceneActorContact_MotionFlags(actor, 0x10);
        if (flags) {
            SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 8);
            SceneActorChase_SetControl(actor, group->routeChoiceControl, 0x13);
        } else {
            if (actor->base.behaviorFlags & 0x10)
                SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 7);
            else
                SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, 2);
            SceneActorChase_SetControl(actor, actor->base.onAlternateEntry, 1);
        }
    } else
        actor->base.stateTimer++;
}
