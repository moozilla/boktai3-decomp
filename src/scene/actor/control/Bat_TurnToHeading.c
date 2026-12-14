#include "scene/actor/scene_actor_control_phase.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
void Bat_TurnToHeading(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor))
        actor->base.body.direction = actor->base.tracking.heading;
    SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 2, 0);
    actor->base.stateTimer++;
}
