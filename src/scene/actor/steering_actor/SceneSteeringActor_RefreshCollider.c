#include "scene/motion/scene_steering_actor.h"
void SceneSteeringActor_RefreshCollider(struct SceneSteeringActor *p)
{
    Collider_SetPosition(&p->collider, &p->position, 0);
    Collider_Refresh(&p->collider);
}
