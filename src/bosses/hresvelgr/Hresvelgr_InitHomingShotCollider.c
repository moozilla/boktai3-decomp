#include "global.h"
#include "scene/collision/packed_contact_vector.h"
#include "scene/collision/contact_collider.h"
/* Tentative homing-shot layout, established by its collider and position uses. */
struct HomingShot {
    u8 unknown0[0x1c];
    struct ContactPosition position;
    u8 unknown24[0x18];
    struct ContactCollider collider;
};
void Collider_Init(void *, u16, u32, u32, u32, const void *, const void *);
void Collider_SetPosition(void *, void *, u32);
void Collider_SetCallback(void *, void *, void *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void Hresvelgr_OnHomingShotCollision(void);
void Hresvelgr_InitHomingShotCollider(struct HomingShot *shot, s32 attack, s32 force, s32 arg)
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
    Collider_SetPosition(collider, &shot->position, 0);
    Collider_SetCallback(collider, Hresvelgr_OnHomingShotCollision, shot);
    Collider_SetAttackProperties(collider, attack, force, 0, 0x40000, arg);
}
