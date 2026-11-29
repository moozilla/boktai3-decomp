#include "system/clock/sun_clock.h"
#include "link/session/session_save.h"

/* Sun clock: time-of-day spans and the light phase (0x08228928-0x08228C10). */
/* Recompute the spans and the phase, initializing the clock first if needed. */
void SunClock_Refresh(void)
{
    if (!gClockSynced)
        Clock_SyncFromRtc();
    SunClock_Update();
}

/* Set time A (hour, minute), one hour later in daylight-saving mode. */
void SunClock_SetSunrise(s32 hour, s32 minute)
{
    gSunClock.hourA = hour;
    gSunClock.minuteA = minute;
    if (gSessionState->daylightSaving) {
        gSunClock.hourA = hour + 1;
        if (gSunClock.hourA > 23)
            gSunClock.hourA = hour - 23;
    }
    SunClock_Update();
}

/* Set time B (hour, minute), one hour later in daylight-saving mode. */
void SunClock_SetSunset(s32 hour, s32 minute)
{
    gSunClock.hourB = hour;
    gSunClock.minuteB = minute;
    if (gSessionState->daylightSaving) {
        gSunClock.hourB = hour + 1;
        if (gSunClock.hourB > 23)
            gSunClock.hourB = hour - 23;
    }
    SunClock_Update();
}
