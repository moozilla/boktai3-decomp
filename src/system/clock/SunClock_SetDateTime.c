#include "system/clock/sun_clock.h"
u32 Clock_PackDate(s32, s32, s32);
u8 Clock_CalculateWeekday(s32, s32, s32);
s32 Clock_WriteDateTime(s32, s32, s32, u8, u8, u8);
/* Initialize the sun clock for a date (year, month, day) and base time; in mode 1 the
 * result comes from Clock_WriteDateTime, otherwise 1. */
s32 SunClock_SetDateTime(s32 year, s32 month, s32 day, s32 hour, s32 minute, s32 extra, s32 mode)
{
    s32 result;
    gSunClock.stamp = Clock_PackDate(year, month, day);
    gSunClock.field8 = Clock_CalculateWeekday(year, month, day);
    gSunClock.baseHour = hour;
    gSunClock.baseMinute = minute;
    gSunClock.extra6 = extra;
    gSunClock.extra7 = 0;
    if (mode == 1)
        result = Clock_WriteDateTime(year, month, day, gSunClock.baseHour, gSunClock.baseMinute,
                              gSunClock.extra6);
    else
        result = 1;
    SunClock_Update();
    return result;
}
