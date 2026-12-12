#include "system/game_state/game_state.h"

u32 Inventory_GetItemStateValue(u32 i)
{
    return *(i + gGameState->itemStates) & ITEM_STATE_VALUE_MASK;
}
