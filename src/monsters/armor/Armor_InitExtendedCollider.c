#include "global.h"
void Collider_Init(void *, u32, s32, s32, s32, s32, s32);
void Collider_SetCallback(void *, s32, s32);
s32 Collider_Refresh(void *);
void Collider_SetPosition(void *, s32, s32);
void Collider_SetBodyProperties(void *, s32, s32, s32);
/* A body collider of the Armor (kind 0x4101) with its defense. */
void Armor_InitExtendedCollider(void *collider, u16 id, s32 defense, s32 position, s32 offset,
                                s32 bounds, s32 callback, s32 owner)
{
    Collider_Init(collider, id, 0x4101, 0, 0x10, bounds, offset);
    if (callback != 0)
        Collider_SetCallback(collider, callback, owner);
    Collider_Refresh(collider);
    Collider_SetPosition(collider, position, 0);
    Collider_SetBodyProperties(collider, defense, 0x100, 0);
}
