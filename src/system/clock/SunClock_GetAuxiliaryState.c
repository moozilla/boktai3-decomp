// COMPILER: old_agbcc
#include "system/clock/sun_clock.h"
/* Clock_CheckRtcDate falls back to a fixed date when the RTC cannot be read. */

u8 SunClock_GetAuxiliaryState(void)
{
    return gSunClock.usedFallbackDate;
}
