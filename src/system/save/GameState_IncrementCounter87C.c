#include "system/game_state/game_state.h"

void GameState_IncrementCounter87C(s32 index)
{
    if (*(gGameState->defeatsByPlayer + index) < 9999)
        ++*(gGameState->defeatsByPlayer + index);
}
