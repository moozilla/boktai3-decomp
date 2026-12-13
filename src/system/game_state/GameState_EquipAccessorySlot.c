#include "system/inventory/accessory.h"
#include "system/game_state/game_state.h"

void GameState_EquipAccessorySlot(u32 slot)
{
    s32 id = *(gGameState->accessoryIds + slot);
    *(gGameState->equippedAccessorySlots + GameState_GetAccessoryDefinition(id)->slot) = slot;
}
