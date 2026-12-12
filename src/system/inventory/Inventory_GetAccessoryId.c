#include "system/game_state/game_state.h"

s32 Inventory_GetAccessoryId(u32 i)
{
    return *(gGameState->accessoryIds + i);
}
