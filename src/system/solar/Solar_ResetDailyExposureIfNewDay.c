#include "global.h"
#include "system/game_state/game_state.h"
#include "system/clock/sun_clock.h"
// Compares the saved date and time with now and clears the daily sunlight counters once the sun time has passed then records the time; called by Solar_I
u32 SunClock_GetPackedDate(void);
void Clock_UnpackDate(s32 *, s32 *, s32 *, s32);
u32 Clock_CalculateDateDifference(s32, s32, s32, s32, s32, s32);
u32 Solar_HasExposureCooldownElapsed(void);
s32 Solar_SaveDailyResetTime(void);
void Solar_ResetDailyExposureIfNewDay(void)
{
    u32 date = SunClock_GetPackedDate();
    s32 hour = SunClock_GetBaseHour();
    s32 minute = SunClock_GetBaseMinute();
    s32 sunHour = gSunClock.hourB;
    s32 sunMinute = gSunClock.minuteB;
    s32 a, b, c, d, e, f;
    u32 diff;
    u32 reset;

    Clock_UnpackDate(&a, &b, &c, date);
    Clock_UnpackDate(&d, &e, &f, gGameState->unk4E0);
    diff = Clock_CalculateDateDifference(a, b, c, d, e, f);
    reset = 0;
    if (diff > 1)
        reset = 1;
    else if (diff == 1) {
        if (gGameState->unk4EC || hour > sunHour || (hour == sunHour && minute >= sunMinute))
            reset = 1;
    } else {
        u32 before, after;
        before = 0;
        if (gGameState->unk4E4 < sunHour)
            before = 1;
        else if (gGameState->unk4E4 == sunHour && gGameState->unk4E8 < sunMinute)
            before = 1;
        after = 0;
        if (hour > sunHour || (hour == sunHour && minute >= sunMinute))
            after = 1;
        if (before && after)
            reset = 1;
    }
    if (reset) {
        s32 *amount, *other;
        *(u16 *)gGameState->unk500 = 0;
        *(u16 *)&gGameState->playerParticleRate = 0;
        amount = &gGameState->solarExposure;
        *amount = 0;
        other = &gGameState->unk508;
        *other = 0;
        *(u16 *)&gGameState->rainnotActive = 0;
        *(u16 *)&gGameState->reverseRainnotActive = 0;
    }
    if (gGameState->solarExposure > 29999 && Solar_HasExposureCooldownElapsed()) {
        s32 *amount = &gGameState->solarExposure;
        *amount = 0;
        *(u16 *)&gGameState->playerParticleRate = 0;
    }
    Solar_SaveDailyResetTime();
}
