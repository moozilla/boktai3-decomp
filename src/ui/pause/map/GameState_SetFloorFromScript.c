#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

void GameState_SetFloorFromScript(void)
{
    if (Script_SeekToKeyword('f'))
        gGameState->savedY = Script_GetValue();
}
