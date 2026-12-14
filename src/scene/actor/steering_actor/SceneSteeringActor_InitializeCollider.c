#include "scene/motion/scene_steering_actor.h"
void SceneSteeringActor_RequestDeparture(u32, u32, struct SceneSteeringActor *);
void SceneSteeringActor_InitializeCollider(struct SceneSteeringActor *actor, u32 power,
                                           u32 knockbackPower, u32 reactionFlags,
                                           u32 invincibilityFrames, u32 unusedE, u32 unusedF,
                                           u32 unusedG)
{
    struct ContactPosition size, offset;
    size.x = 64;
    size.y = 128;
    size.z = 64;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    Collider_Init(&actor->collider, 0, 0x2403, 0, 16, &size, &offset);
    Collider_SetAttackProperties(&actor->collider, power, knockbackPower, 0, reactionFlags,
                                 invincibilityFrames);
    Collider_SetCallback(&actor->collider, SceneSteeringActor_RequestDeparture, actor);
    Collider_SetPosition(&actor->collider, &actor->position, 0);
}
