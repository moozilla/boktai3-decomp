#include "global.h"
#include "system/game_state/game_state.h"

void GameState_RecordCourseBestRank(u32 course, u32 rank)
{
    if (course <= 11 && rank <= 5) {
        if (*(gGameState->courseBestRanks + course) == -1)
            *(gGameState->courseBestRanks + course) = rank;
        else if (*(gGameState->courseBestRanks + course) > (s32)rank)
            *(gGameState->courseBestRanks + course) = rank;
    }
}
