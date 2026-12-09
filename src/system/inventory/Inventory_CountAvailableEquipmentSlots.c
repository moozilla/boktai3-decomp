#include "global.h"
// Counts equipment slots that are empty or grouped and not assigned
s32 Inventory_GetEquipmentId(u32);
bool32 Inventory_IsEquipmentAssigned(s32);
struct EquipmentInfo {
    u8 unk0[6];
    u16 unk6;
    u8 pad[24];
};
extern struct EquipmentInfo gEquipmentDefinitions[];

s32 Inventory_CountAvailableEquipmentSlots(void)
{
    s32 count = 0;
    s32 i;
    for (i = 0; i <= 15; i++) {
        s32 id = Inventory_GetEquipmentId(i);
        if ((id == 0xff || gEquipmentDefinitions[id].unk6 != 0) && !Inventory_IsEquipmentAssigned(i))
            count++;
    }
    return count;
}
