#include "system/game_state/game_state.h"

u32 Inventory_GetAccessoryObtainedFlag(s32 id)
{
    u32 *flags;

    if (id < 32) {
        flags = &gGameState->discoveredAccessories[0];
    } else {
        flags = &gGameState->discoveredAccessories[1];
        id -= 32;
    }
    return *flags & (1 << id);
}
