#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "global.h"
#include "scene/actor/scene_actor_reset.h"
void SceneActorControl_UpdateSavedControlPhase(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.stateEntered)) {
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
    } else {
        if (!actor->base.stateTimer)
            Trigger_ConsumePending(actor->base.receiver, 1);
        ++actor->base.stateTimer;
    }
}
