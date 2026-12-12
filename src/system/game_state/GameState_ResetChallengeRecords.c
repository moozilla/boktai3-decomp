#include "global.h"
#include "system/game_state/game_state.h"
void GameState_ResetChallengeRecords(void)
{
    s32 i;

    for (i = 0; i < 12; i++) {
        *(gGameState->courseBestTimes + i) = -1;
        *(gGameState->courseBestRanks + i) = -1;
    }
}
