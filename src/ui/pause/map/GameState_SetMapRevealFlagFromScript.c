#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

void GameState_SetMapRevealFlagFromScript(void)
{
    if (Script_SeekToKeyword('i'))
        gGameState->unk5B8 |= 1 << Script_GetValue();
}
