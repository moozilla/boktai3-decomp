#include "global.h"
#include "system/game_state/game_state.h"
#include "system/clock/sun_clock.h"
// Stores the current date and hour and minute and whether it is before the sun time in GameState 0x4E0-0x4EC for the daily reset check
u32 SunClock_GetPackedDate(void);
s32 Solar_SaveDailyResetTime(void)
{
    s32 minute;
    u32 beforeSunrise;
    s32 sunHour, sunMinute;
    struct GameState *state;

    gGameState->unk4E0 = SunClock_GetPackedDate();
    gGameState->unk4E4 = SunClock_GetBaseHour();
    minute = SunClock_GetBaseMinute();
    state = gGameState;
    state->unk4E8 = minute;
    sunHour = gSunClock.hourB;
    sunMinute = gSunClock.minuteB;
    beforeSunrise = 0;
    if (state->unk4E4 < sunHour || (state->unk4E4 == sunHour && minute < sunMinute))
        beforeSunrise = 1;
    gGameState->unk4EC = beforeSunrise;
}
