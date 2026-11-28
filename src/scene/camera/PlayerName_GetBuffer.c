#include "global.h"

#include "system/game_state/game_state.h"
u8 *PlayerName_GetBuffer(void)
{
    return gGameState->playerName;
}
