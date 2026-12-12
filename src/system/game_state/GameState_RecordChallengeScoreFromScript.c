#include "engine/engine.h"

s32 GameState_RecordCourseBestTime(u32 index, s32 value);
void GameState_RecordCourseTimeFromScript(void)
{
    u32 course = Script_GetKeywordValue('c', -1);
    u32 time = Script_GetKeywordValue('t', -1);
    if (course <= 11 && time <= 60000)
        GameState_RecordCourseBestTime(course, time);
}
