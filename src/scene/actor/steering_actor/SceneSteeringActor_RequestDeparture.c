#include "scene/motion/scene_steering_actor.h"
void SceneSteeringActor_RequestDeparture(u32 collider, u32 other, struct SceneSteeringActor *actor)
{
    actor->state = STEERING_DEPART;
    actor->enter = 1;
}
