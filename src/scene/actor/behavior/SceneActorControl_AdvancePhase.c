#include "global.h"
#include "scene/motion/scene_actor_terrain_reaction.h"

void SceneActorControl_AdvancePhase(struct ChaseActor *actor)
{
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    actor->base.stateTimer++;
}
