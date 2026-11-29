#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

/* Script: clears bit -i of area -s (default: game state +0x5AC) in the words
   at +0x5C0; counterpart of GameState_SetAreaFlagFromScript. */
void GameState_ClearAreaFlagFromScript(void)
{
    s32 area;

    if (Script_SeekToKeyword('s'))
        area = Script_GetValue();
    else
        area = (s16)gGameState->savedX;
    if (Script_SeekToKeyword('i')) {
        s32 bit = Script_GetValue();

        *(gGameState->mapMarkerFlags + area) &= ~(1 << bit);
    }
}
