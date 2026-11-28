#include "global.h"
#include "engine/engine.h"
#include "effects/orbits/explosion_effect.h"

#include "scene/collision/packed_contact_vector.h"

void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void ExplosionEffect_InitCollider(struct ExplosionEffect *effect, struct ContactCollider *collider,
                                  u32 collisionId, s32 attack, s32 arg4, s32 arg5, s32 arg6)
{
    struct PackedContactVector size, offset;
    u32 flags;

    size.x = 128;
    size.y = 128;
    size.z = 128;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    flags = 0x2001;
    if (attack <= 0)
        flags |= 4;
    Collider_Init(collider, 0, flags, 0, (u16)collisionId, &size, &offset);
    Collider_SetAttackProperties(collider, attack, arg4, 512, arg5, arg6);
    Collider_SetCallback(collider, 0, effect);
}
