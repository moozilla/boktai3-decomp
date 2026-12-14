#include "global.h"
#include "engine/engine.h"
#include "scene/collision/packed_contact_vector.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
void Hresvelgr_OnSecondaryContact(void);
void Collider_SetBodyProperties(void *, s32, s32, s32);
void Hresvelgr_InitLowerBodyCollider(struct HresvelgrTravelActor *actor, s32 damageShift)
{
    struct ContactCollider *collider = &actor->bodyColliders[1];
    struct PackedContactVector size, offset;
    size.x = 256;
    size.y = 256;
    size.z = 256;
    offset.x = 0;
    offset.y = -128;
    offset.z = 0;
    Collider_Init(collider, 0, 0x5101, 0, 16, &size, &offset);
    Collider_SetPosition(collider, &actor->base.body.position, 0);
    Collider_SetCallback(collider, Hresvelgr_OnSecondaryContact, actor);
    Collider_SetBodyProperties(collider, damageShift, 0x810, 32);
    Collider_Refresh(collider);
}
