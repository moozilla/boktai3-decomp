#include "scene/actor/scene_actor_control_phase.h"
void SceneActorControl_UpdatePersistentAnimation(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeFlag(&actor->base.controlEntered))
        SceneActorAnimation_SelectDirectionFlagsVariant((void *)actor, 15, 0);
    actor->base.restart = 0;
}
