#include "global.h"
#include "system/game_state/game_state.h"

s32 Inventory_GetAccessoryId(u32);
u32 GameState_HasEquippedAccessory(s32 id)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (Inventory_GetAccessoryId(*(gGameState->equippedAccessorySlots + i)) == id)
            return 1;
    }
    return 0;
}
