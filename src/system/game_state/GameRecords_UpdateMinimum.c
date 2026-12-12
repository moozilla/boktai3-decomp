#include "gba/offsetof.h"
#include "system/game_state/game_state.h"
static inline s32 ClampRecord(s32 value)
{
    s32 result = value;
    if (value > 60000)
        result = 60000;
    else if (value < 0)
        result = 0;
    return result;
}

s32 GameRecords_UpdateMinimum(u32 index, s32 value)
{
    struct GameState *state;
    s32 *record;
    if (index > 11 || value < 0)
        return -1;
    value = ClampRecord(value);
    state = gGameState;
    record = (s32 *)(index * sizeof(*record) + (u32)state
                     + offsetof(struct GameState, courseBestTimes));
    if (*record != -1 && *record <= value)
        return -1;
    *record = value;
    return 1;
}
