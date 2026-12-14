#include "scene/actor/scene_actor_control_phase.h"
#include "monsters/bat.h"
void SceneActorControl_UpdateFacingAnimation(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    u8 changed = SceneActorControl_TakeFlag(&actor->base.controlEntered);
    if (changed) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
        bat->savedDirection = actor->base.body.direction;
    } else if (bat->savedDirection != actor->base.body.direction) {
        SceneActorAnimation_SelectDirectionalEntry((void *)actor, 1);
        bat->savedDirection = actor->base.body.direction;
    } else
        actor->base.restart = changed;
}
