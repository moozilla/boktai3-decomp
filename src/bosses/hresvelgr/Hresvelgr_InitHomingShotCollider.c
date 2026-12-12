#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "scene/collision/packed_contact_vector.h"

void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);

void Hresvelgr_InitHomingShotCollider(struct HresvelgrEffectEntry *shot, s32 attack, s32 force,
                                      s32 invincibilityFrames)
{
    struct PackedContactVector size, offset;
    struct ContactCollider *collider = &shot->collider;

    size.x = 0x20;
    size.y = 0x40;
    size.z = 0x20;
    offset.x = 0;
    offset.y = 0x20;
    offset.z = 0;

    Collider_Init(collider, 0, 0x2001, 0, 0x10, &size, &offset);
    Collider_SetPosition(collider, &shot->sprite.position, 0);
    Collider_SetCallback(collider, Hresvelgr_OnHomingShotCollision, shot);
    Collider_SetAttackProperties(collider, attack, force, 0, 0x40000, invincibilityFrames);
}
