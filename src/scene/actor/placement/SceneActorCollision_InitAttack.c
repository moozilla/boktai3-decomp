#include "scene/collision/scene_actor_collision.h"
void SceneActorCollision_InitAttack(struct ChaseActor *actor, void *size, void *offset,
                                    void *callback, u32 index, void *owner)
{
    struct ContactCollider *collider = &actor->base.colliderB;
    u32 flags = 0x2401;
    Collider_Init(collider, actor->base.body.id, flags, 0, 16, size, offset);
    {
        u16 power = actor->base.attacks.first[index];
        u16 knockbackPower = actor->base.attacks.second[index];
        u32 reactionFlags = actor->base.attacks.flags[index];
        u16 invincibilityFrames = actor->base.attacks.parameter[index];
        Collider_SetAttackProperties(collider, power, knockbackPower, 0, reactionFlags,
                                     invincibilityFrames);
    }
    Collider_SetPosition(collider, &actor->base.body.position, 0);
    Collider_SetCallback(collider, callback, owner);
}
