#include "global.h"
#include "system/game_state/game_state.h"
s32 GameState_GetChallengeBestScore(u32 i)
{
    s32 result;

    if (i <= 11)
        result = *(gGameState->courseBestTimes + i);
    else
        result = -1;
    return result;
}
