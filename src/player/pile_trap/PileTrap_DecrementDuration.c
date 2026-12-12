#include "global.h"
#include "system/game_state/game_state.h"
void PileTrap_DecrementDuration(void)
{
    if (gGameState->carriedSoll <= 1)
        gGameState->carriedSoll = 0;
    else
        gGameState->carriedSoll--;
}
