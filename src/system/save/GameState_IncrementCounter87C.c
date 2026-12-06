#include "global.h"
#include "system/game_state/game_state.h"
// Increments a halfword of the GameState counter87C array at an index capped at 9999; the counters' meaning is unknown
void GameState_IncrementCounter87C(s32 index)
{
    if ((s16)(&gGameState->counter87C)[index] < 9999)
        (&gGameState->counter87C)[index]++;
}
