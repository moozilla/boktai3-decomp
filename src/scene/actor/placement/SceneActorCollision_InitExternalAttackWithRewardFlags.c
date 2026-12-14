#include "scene/collision/scene_actor_collision.h"
void SceneActorCollision_InitExternalAttackWithRewardFlags(struct ChaseActor *actor,
                                                       struct ContactCollider *collider, void *size,
                                                       void *offset, void *callback, u32 index,
                                                       u32 rewardFlags, void *owner)
{
    {
        u32 flags = 0x2001;
        Collider_Init(collider, actor->base.body.id, flags, 0, 16, size, offset);
    }
    {
        u16 power = actor->base.attacks.first[index];
        u16 knockbackPower = actor->base.attacks.second[index];
        u32 reactionFlags = actor->base.attacks.flags[index];
        u16 invincibilityFrames = actor->base.attacks.parameter[index];
        Collider_SetAttackProperties(collider, power, knockbackPower, rewardFlags, reactionFlags,
                                     invincibilityFrames);
    }
    Collider_SetPosition(collider, &actor->base.body.position, 0);
    Collider_SetCallback(collider, callback, owner);
}
