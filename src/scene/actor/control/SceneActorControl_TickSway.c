#include "scene/actor/scene_actor_control_motion.h"
#include "monsters/bat.h"
void SceneActorControl_TickSway(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    if (bat->sway > 320) {
        bat->swayStep = -1;
        bat->sway = 320;
    } else if (bat->sway < -320) {
        bat->swayStep = 1;
        bat->sway = -320;
    }
    bat->sway += bat->swayStep * 12;
}
