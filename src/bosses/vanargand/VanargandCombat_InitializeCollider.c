#include "global.h"
#include "bosses/vanargand/paired_scene_actor.h"
#include "engine/engine.h"
#include "scene/collision/packed_contact_vector.h"
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void VanargandCombat_OnColliderEventNoOp(void);
void VanargandCombat_InitializeCollider(struct PairedSceneHalf *status, s32 power, s32 force,
                                        s32 value)
{
    struct ContactCollider *collider = &status->bodyCollider;
    struct PackedContactVector size, offset;
    size.x = 0x70;
    size.y = 0x100;
    size.z = 0x70;
    offset.x = 0;
    offset.y = 0x80;
    offset.z = 0;
    Collider_Init(collider, 0, 0x2001, 0, 0x10, &size, &offset);
    Collider_SetPosition(collider, &status->sprite.position, 0);
    Collider_SetCallback(collider, VanargandCombat_OnColliderEventNoOp, status);
    if (status->mode == 0)
        Collider_SetAttackProperties(collider, power, force, 0, 1, value);
    else
        Collider_SetAttackProperties(collider, power, force, 0, 2, value);
}
