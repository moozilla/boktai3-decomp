#include "scene/collision/scene_actor_collision.h"
void SceneActorCollision_InitBodyWithFlags(struct ChaseActor *actor, void *size, void *offset,
                                           void *callback, void *owner, u32 flags)
{
    struct ContactCollider *collider = &actor->base.colliderA;
    Collider_Init(collider, (u16)actor->base.body.id, (u16)flags, 0, 16, size, offset);
    Collider_SetBodyProperties(collider, actor->base.bodyPower,
                               actor->base.bodyAttributes,
                               actor->base.bodyWeakness);
    Collider_SetPosition(collider, &actor->base.body.position, 0);
    Collider_SetCallback(collider, callback, owner);
    Collider_Refresh(collider);
}
