#include "engine/engine.h"

void GameState_RecordCourseBestRank(u32, u32);
void GameState_RecordCourseRankFromScript(void)
{
    u32 course = Script_GetKeywordValue('c', -1);
    u32 rank = Script_GetKeywordValue('r', -1);
    if (course <= 11 && rank <= 4)
        GameState_RecordCourseBestRank(course, rank);
}
