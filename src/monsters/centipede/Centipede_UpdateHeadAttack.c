#include "scene/actor/scene_actor_state.h"
#include "global.h"
#include "scene/actor/scene_actor_placement.h"
#include "scene/collision/scene_actor_collision.h"

void Collider_SetAttackProperties(void *, u32, u32, u32, u32, u32);

void Centipede_UpdateHeadAttack(struct ChaseActor *actor)
{
    if (SceneActorPlacement_IsUnavailable(&actor->base))
        return;
    {
        u32 busy = 0xA027;
        u16 mask;
        if (busy & actor->base.motionFlags)
            return;
        mask = 0x100;
        if (actor->base.motionFlags & mask) {
            struct ContactCollider *collider = &actor->base.colliderB;
            u16 first, second, parameter;
            u32 flags;
            collider->flags &= ~mask;
            first = actor->base.attacks.first[1];
            second = actor->base.attacks.second[1];
            flags = actor->base.attacks.flags[1];
            parameter = actor->base.attacks.parameter[1];
            Collider_SetAttackProperties(collider, first, second, 0, flags, parameter);
            return;
        }
        {
            struct ContactCollider *collider = &actor->base.colliderB;
            u16 first, second, parameter;
            u32 flags;
            collider->flags |= mask;
            first = actor->base.attacks.first[0];
            second = actor->base.attacks.second[0];
            flags = actor->base.attacks.flags[0];
            parameter = actor->base.attacks.parameter[0];
            Collider_SetAttackProperties(collider, first, second, 0, flags, parameter);
        }
    }
}
