#include "system/game_state/game_state.h"

/* Sets bit `id` of the 64-bit flag set in discoveredAccessories. */
void Inventory_RecordAccessory(u32 id)
{
    if ((s32)id > 31)
        gGameState->discoveredAccessories[1] |= 1 << (id - 32);
    else
        gGameState->discoveredAccessories[0] |= 1 << id;
}
