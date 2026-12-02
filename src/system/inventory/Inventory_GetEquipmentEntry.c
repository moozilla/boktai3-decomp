#include "system/game_state/game_state.h"
struct SceneValueEquipment *Inventory_GetEquipmentEntry(u32 i)
{
    return &gGameState->itemStorage.itemRecords.equipmentEntries[i];
}
