#include "global.h"
void Collider_Init(void *, u32, s32, s32, s32, s32, s32);
void Collider_SetCallback(void *, s32, s32);
void Collider_SetPosition(void *, s32, s32);
/* An attack collider of the Armor (kind 0x2101). */
void Armor_InitCollider(void *collider, u16 id, s32 position, s32 offset, s32 bounds, s32 callback,
                        s32 owner)
{
    Collider_Init(collider, id, 0x2101, 0, 0x10, bounds, offset);
    if (callback != 0)
        Collider_SetCallback(collider, callback, owner);
    Collider_SetPosition(collider, position, 0);
}
