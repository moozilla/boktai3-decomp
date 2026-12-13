#include "gba/offsetof.h"
#include "system/game_state/game_state.h"
static inline s32 ClampCourseTime(s32 time)
{
    s32 result = time;
    if (time > 60000)
        result = 60000;
    else if (time < 0)
        result = 0;
    return result;
}

s32 GameState_RecordCourseBestTime(u32 course, s32 time)
{
    struct GameState *state;
    s32 *record;
    if (course > 11 || time < 0)
        return -1;
    time = ClampCourseTime(time);
    state = gGameState;
    record = (s32 *)(course * sizeof(*record) + (u32)state
                     + offsetof(struct GameState, courseBestTimes));
    if (*record != -1 && *record <= time)
        return -1;
    *record = time;
    return 1;
}
