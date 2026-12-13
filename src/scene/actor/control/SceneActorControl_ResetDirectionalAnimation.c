#include "scene/actor/scene_actor_control_phase.h"

void SceneActorControl_ResetDirectionalAnimation(struct ChaseActor *actor)
{
    if (actor->base.controlEntered)
        actor->base.controlEntered = 0;
    SceneActorAnimation_SelectDirectionalEntry((struct RoomActor *)actor, 0);
}
