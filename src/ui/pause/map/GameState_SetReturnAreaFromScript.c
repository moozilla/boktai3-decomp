#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

void GameState_SetReturnAreaFromScript(void)
{
    if (Script_SeekToKeyword('s'))
        gGameState->savedZ = Script_GetValue();
}
