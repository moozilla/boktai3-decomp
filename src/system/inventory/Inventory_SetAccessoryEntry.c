#include "system/game_state/game_state.h"

void Inventory_RecordAccessory(u32);
void Inventory_SetAccessoryEntry(u32 i, u32 id)
{
    Inventory_RecordAccessory(id);
    *(gGameState->accessoryIds + i) = id;
}
