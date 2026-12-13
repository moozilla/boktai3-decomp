#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_turn.h"

// confidence=low: approaches the active route descriptor and consumes its trigger on arrival.

s32 Callback_InvokeActor(void *, void *);
u8 SceneActorBehavior_AccelerateTowardDescriptor(void *, void *, u32, u32, s32);

void SceneActorControl_UpdateTriggerApproach(struct ChaseActor *actor)
{
    struct SceneActorChaseGroup *group = &actor->group;
    s32 speed;
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorTerrain_InstallControl(actor, actor->base.onAlternateEntry, 1);
    } else {
        SceneActorAnimation_SelectDirectionalEntry(actor, 1);
        speed = Callback_InvokeActor(actor, actor->base.animationQuery.opaque);
        SceneActorTurn_ApplyActorDuration(actor);
        if (SceneActorBehavior_AccelerateTowardDescriptor(actor, group->route, 32, 32, speed)) {
            Trigger_ConsumePending(actor->base.receiver, 1);
            SceneActorTerrain_EnterState(actor, 2, 0, 2);
            SceneActorTerrain_InstallControl(actor, actor->base.onStanding, 0);
        } else {
            actor->base.stateTimer++;
        }
    }
}
