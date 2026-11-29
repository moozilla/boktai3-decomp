#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

void GameState_SetReturnFloorFromScript(void)
{
    if (Script_SeekToKeyword('f'))
        gGameState->unk5B2 = Script_GetValue();
}
