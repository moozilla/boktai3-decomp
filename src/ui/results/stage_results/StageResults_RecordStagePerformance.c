#include "global.h"
s32 GameState_GetResultTimer(void);
s32 GameState_GetResultIndex(void);
void GameState_RecordCourseBestRank(s32, s32);
s32 GameState_RecordCourseBestTime(s32, s32);
s32 StageResults_RecordStagePerformance(s32 rank)
{
    s32 time = GameState_GetResultTimer();
    s32 index = GameState_GetResultIndex();
    GameState_RecordCourseBestRank(index, rank);
    if (GameState_RecordCourseBestTime(index, time) > 0)
        return 1;
    return -1;
}
