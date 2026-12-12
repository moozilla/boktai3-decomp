#include "system/inventory/accessory.h"
#include "system/game_state/game_state.h"
u8 Inventory_GetAccessoryEquipSlot(u32 i)
{
    return GameState_GetAccessoryDefinition(*(gGameState->accessoryIds + i))->slot;
}
