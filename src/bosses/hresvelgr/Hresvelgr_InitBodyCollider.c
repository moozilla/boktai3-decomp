#include "global.h"
#include "engine/engine.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_OnBodyContact(void);
void Collider_SetBodyProperties(void *, s32, s32, s32);

static inline void SetVector(struct ContactPosition *v, s32 x, s32 y, s32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

void Hresvelgr_InitBodyCollider(struct HresvelgrTravelActor *actor, s32 damageShift)
{
    struct ContactCollider *collider = &actor->bodyColliders[0];
    struct ContactPosition size;
    struct ContactPosition offset;
    size.x = 256;
    size.y = 256;
    size.z = 256;
    offset.x = 0;
    offset.y = 320;
    offset.z = 0;
    actor->bodyOffset = offset;
    SetVector(&actor->bodyRotation, 0, 64, 0);
    Collider_Init(collider, 0, 0x5101, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &actor->base.body.position, 0);
    Collider_SetCallback(collider, Hresvelgr_OnBodyContact, actor);
    Collider_SetBodyProperties(collider, damageShift, 0x810, 32);
    Collider_Refresh(collider);
}
