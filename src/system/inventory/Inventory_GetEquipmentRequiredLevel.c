#include "global.h"
// Returns the requiredLevel byte of the definition for the equipment in a slot
s32 Inventory_GetEquipmentId(u32);
struct EquipmentInfo {
    u8 unk0;
    u8 unk1;
    u8 unk2;
    u8 pad[29];
};
extern struct EquipmentInfo gEquipmentDefinitions[];

u8 Inventory_GetEquipmentRequiredLevel(u32 slot)
{
    return gEquipmentDefinitions[Inventory_GetEquipmentId(slot)].unk2;
}
