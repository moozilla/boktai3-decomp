#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

void GameState_SetWorldMapFlagFromScript(void)
{
    if (Script_SeekToKeyword('i'))
        gGameState->unk5BC |= 1 << Script_GetValue();
}
