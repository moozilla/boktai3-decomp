#include "global.h"
#include "link/session/session_save.h"
s32 Script_GetKeywordValue(u32, s32);
s32 SaveData_SetPointsFromScript(void)
{
    s32 points = Script_GetKeywordValue('p', gSessionState->points);
    if (points < 0)
        points = 0;
    else if (points > SESSION_POINTS_MAX)
        points = SESSION_POINTS_MAX;
    gSessionState->points = points;
    return points;
}
