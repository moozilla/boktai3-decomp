#include "scene/actor/scene_actor_control_begin.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"

u8 SceneActorReaction_BeginContactResponse(struct ChaseActor *);
void SceneActorControl_UpdateEntryTransition(struct ChaseActor *actor)
{
    struct SceneActorRegistryControlGroup *group = &actor->group.common;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorTerrain_InstallControl(actor, actor->base.onEntry, 2);
    }
    if (!(u8)Callback_InvokeActor(actor, actor->base.contactQuery.opaque)) {
        if (!SceneActorReaction_BeginContactResponse(actor)) {
            if (actor->base.stepDone) {
                SceneActorAnimation_SelectDirectionalEntry(actor, 0);
                SceneActorBehavior_WriteSelector(12, &actor->base.behavior);
                actor->base.stateTimer = 0;
                actor->base.stateEntered = 1;
                SceneActorControl_Begin(actor, group->gate.control, 26);
            } else {
                ++actor->base.stateTimer;
            }
        }
    }
}
