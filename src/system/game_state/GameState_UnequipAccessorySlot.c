#include "global.h"
#include "system/game_state/game_state.h"
void GameState_UnequipAccessorySlot(s32 slot)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (*(gGameState->equippedAccessorySlots + i) == slot)
            *(gGameState->equippedAccessorySlots + i) = -1;
    }
}
