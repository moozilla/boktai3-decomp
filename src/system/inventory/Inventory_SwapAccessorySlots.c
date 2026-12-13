#include "system/game_state/game_state.h"
void Inventory_SwapAccessorySlots(s32 first, s32 second)
{
    s32 id = *(gGameState->accessoryIds + first);
    s32 i;

    *(gGameState->accessoryIds + first) = *(gGameState->accessoryIds + second);
    *(gGameState->accessoryIds + second) = id;
    for (i = 0; i < 4; i++) {
        if (*(gGameState->equippedAccessorySlots + i) == first)
            *(gGameState->equippedAccessorySlots + i) = second;
        else if (*(gGameState->equippedAccessorySlots + i) == second)
            *(gGameState->equippedAccessorySlots + i) = first;
    }
}
