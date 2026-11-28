#include "effects/projectiles/homing_projectile.h"
#include "scene/collision/packed_contact_vector.h"

static inline void ClearPosition(void *position)
{
    u32 zero = 0;
    CpuSet(&zero, position, 0x05000002);
}
void Sprite_InitUnlinked(void *, void *, s32);
void Collider_Init(void *, u16, u32, u32, u32, void *, void *);
void Collider_SetCallback(void *, void *, void *);
void Collider_SetBodyProperties(void *, s32, s32, s32);
s32 Collider_Refresh(void *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void HomingProjectile_BeginImpact(void *, void *, struct HomingSlot *);
void HomingProjectile_OnSecondaryCollision(void);

void HomingProjectile_InitializeSlot(void *manager, struct HomingSlot *p, u32 slotIndex)
{
    struct HomingParams *params = &p->params;
    struct PackedContactVector size, offset;
    struct HomingCollider *collider;
    HomingProjectile_InitParams(params);
    p->lifetime = 0;
    ClearPosition(&p->velocity);
    Sprite_InitUnlinked(&p->sprite, &p->graphics, 1);
    p->slotIndex = slotIndex;
    collider = &p->primaryCollider;
    size.x = 40;
    size.y = 128;
    size.z = 40;
    offset.x = 0;
    offset.y = 128;
    offset.z = 0;
    Collider_Init(collider, 0, 0x4001, 0, 16, &size, &offset);
    Collider_SetCallback(collider, HomingProjectile_BeginImpact, p);
    Collider_SetBodyProperties(collider, params->body, 0x402, 1);
    Collider_Refresh(collider);
    collider->flags |= 4;
    collider = &p->secondaryCollider;
    size.x = 64;
    size.y = 128;
    size.z = 64;
    offset.x = 0;
    offset.y = 128;
    offset.z = 0;
    Collider_Init(collider, 0, 0x2001, 0, 16, &size, &offset);
    Collider_SetCallback(collider, HomingProjectile_OnSecondaryCollision, p);
    Collider_SetAttackProperties(collider, params->attack, params->element, 0, 0,
                                 params->attackFlags);
}
