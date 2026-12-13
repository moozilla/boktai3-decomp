#include "global.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_behavior.h"

void SceneActorControl_AdvancePhaseIfFlagged(struct ChaseActor *actor)
{
    if (actor->base.stateEntered)
        actor->base.stateEntered = 0;
    if (SceneActorBehavior_MotionBits(2, actor))
        actor->base.stateTimer++;
}
