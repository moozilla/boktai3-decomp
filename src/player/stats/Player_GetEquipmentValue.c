#include "global.h"

void Inventory_InitEquipmentEntryFromDescriptor(const void *, s32 *);
s32 Player_EvaluateItemStatA(s32 *, s32);

s32 Player_GetEquipmentValue(const void *descriptor)
{
    s32 buf[4];

    Inventory_InitEquipmentEntryFromDescriptor(descriptor, buf);
    return Player_EvaluateItemStatA(buf, 0);
}
