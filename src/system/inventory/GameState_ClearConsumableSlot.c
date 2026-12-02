#include "system/game_state/game_state.h"

void GameState_ClearConsumableSlot(u32 i)
{
    *(i + gGameState->itemStorage.table160) = -1;
}
