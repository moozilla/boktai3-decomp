#include "system/game_state/game_state.h"
// Swaps the item ids and packed states of two consumable slots; used by the shop and pause menu and Inventory_SortConsumables
s32 Inventory_GetItemPackedState(s32);
void Inventory_SetItemPackedState(s32, u32);
void Inventory_SwapConsumableSlots(s32 a, s32 b)
{
    s32 value = *(a + gGameState->table0A0);

    *(a + gGameState->table0A0) = *(b + gGameState->table0A0);
    *(b + gGameState->table0A0) = value;
    value = Inventory_GetItemPackedState(a);
    Inventory_SetItemPackedState(a, Inventory_GetItemPackedState(b));
    Inventory_SetItemPackedState(b, value);
}
