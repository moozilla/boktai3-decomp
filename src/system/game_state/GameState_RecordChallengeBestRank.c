#include "global.h"
#include "system/game_state/game_state.h"

void GameState_RecordChallengeBestRank(u32 challenge, u32 rank)
{
    if (challenge <= 11 && rank <= 5) {
        if (*(gGameState->courseBestRanks + challenge) == -1)
            *(gGameState->courseBestRanks + challenge) = rank;
        else if (*(gGameState->courseBestRanks + challenge) > (s32)rank)
            *(gGameState->courseBestRanks + challenge) = rank;
    }
}
