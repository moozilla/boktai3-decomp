#include "system/game_state/game_state.h"

u32 Inventory_GetItemOverrideFlag(u32 i)
{
    return *(i + gGameState->itemStates) & ITEM_STATE_OVERRIDE;
}
