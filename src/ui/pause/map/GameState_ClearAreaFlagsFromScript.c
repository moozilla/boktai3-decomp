#include "global.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"

/* Script: clears the flag word of area -s at game state +0x5C0, or all
   fifteen when -s is absent (counterpart of GameState_SetAreaFlagFromScript). */
void GameState_ClearAreaFlagsFromScript(void)
{
    s32 i;

    if (Script_SeekToKeyword('s')) {
        i = Script_GetValue();
        *(gGameState->mapMarkerFlags + i) = 0;
    } else {
        for (i = 0; i < 15; i++)
            *(gGameState->mapMarkerFlags + i) = 0;
    }
}
