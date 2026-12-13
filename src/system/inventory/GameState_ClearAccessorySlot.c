#include "system/game_state/game_state.h"

void GameState_ClearAccessorySlot(u32 i)
{
    *(gGameState->accessoryIds + i) = -1;
}
