#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

void GameState_SetAreaFromScript(void)
{
    if (Script_SeekToKeyword('s'))
        gGameState->savedX = Script_GetValue();
}
