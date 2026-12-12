#include "global.h"
#include "system/game_state/game_state.h"
void MenuPanel_SwapAccessorySlots(u32 source, u32 destination)
{
    s32 old = *(gGameState->accessoryIds + source);
    s32 i;
    *(gGameState->accessoryIds + source) = *(gGameState->accessoryIds + destination);
    *(gGameState->accessoryIds + destination) = old;
    for (i = 0; i <= 3; i++) {
        if (*(gGameState->equippedAccessorySlots + i) == source) {
            if (destination <= 15)
                *(gGameState->equippedAccessorySlots + i) = destination;
            else
                *(gGameState->equippedAccessorySlots + i) = -1;
        } else if (*(gGameState->equippedAccessorySlots + i) == destination) {
            if (source <= 15)
                *(gGameState->equippedAccessorySlots + i) = source;
            else
                *(gGameState->equippedAccessorySlots + i) = -1;
        }
    }
}
