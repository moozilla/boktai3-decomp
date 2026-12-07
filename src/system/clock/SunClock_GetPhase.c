#include "system/clock/sun_clock.h"

/* Whether the base (current) time lies in the window from time A to time B,
   which may wrap past midnight or lie inside one hour. */
static inline int SunClock_IsLit(void)
{
    if (gSunClock.baseHour < gSunClock.hourA) {
        if (gSunClock.hourB < gSunClock.hourA) {
            if (gSunClock.baseHour < gSunClock.hourB)
                return 1;
            if (gSunClock.baseHour == gSunClock.hourB) {
                if (gSunClock.baseMinute < gSunClock.minuteB)
                    return 1;
                return 0;
            }
            return 0;
        }
        if (gSunClock.hourB == gSunClock.hourA) {
            if (gSunClock.minuteB < gSunClock.minuteA)
                return 1;
            return 0;
        }
        return 0;
    }
    if (gSunClock.baseHour == gSunClock.hourA) {
        if (gSunClock.hourB == gSunClock.hourA) {
            /* A and B in this hour: B first, lit unless between B and A */
            if (gSunClock.minuteB < gSunClock.minuteA) {
                if (gSunClock.baseMinute < gSunClock.minuteB)
                    return 1;
                if (gSunClock.baseMinute < gSunClock.minuteA)
                    return 0;
                return 1;
            }
            /* A first: lit between A and B */
            if (gSunClock.minuteA < gSunClock.minuteB) {
                if (gSunClock.baseMinute < gSunClock.minuteA)
                    return 0;
                if (gSunClock.baseMinute < gSunClock.minuteB)
                    return 1;
                return 0;
            }
            return 0;
        }
        if (gSunClock.baseMinute < gSunClock.minuteA)
            return 0;
        return 1;
    }
    if (gSunClock.baseHour < gSunClock.hourB)
        return 1;
    if (gSunClock.baseHour == gSunClock.hourB) {
        if (gSunClock.hourB == gSunClock.hourA) {
            /* A and B in this hour: B first, lit unless between B and A */
            if (gSunClock.minuteB < gSunClock.minuteA) {
                if (gSunClock.baseMinute < gSunClock.minuteB)
                    return 1;
                if (gSunClock.baseMinute < gSunClock.minuteA)
                    return 0;
                return 1;
            }
            /* A first: lit between A and B */
            if (gSunClock.minuteA < gSunClock.minuteB) {
                if (gSunClock.baseMinute < gSunClock.minuteA)
                    return 0;
                if (gSunClock.baseMinute < gSunClock.minuteB)
                    return 1;
                return 0;
            }
            return 0;
        }
        if (gSunClock.baseMinute < gSunClock.minuteB)
            return 1;
        return 0;
    }
    if (gSunClock.hourB < gSunClock.hourA)
        return 1;
    if (gSunClock.hourB == gSunClock.hourA) {
        if (gSunClock.minuteB < gSunClock.minuteA)
            return 1;
        return 0;
    }
    return 0;
}

/* The light phase: lit or not, then the hour before A (spanAHour == 0), the
   hour before B (spanBHour == 0), or neither. SunClock_Update turns the phase
   into a light level. */
u8 SunClock_GetPhase(void)
{
    if (!SunClock_IsLit()) {
        if (gSunClock.spanAHour == 0)
            return 0;
        if (gSunClock.spanBHour == 0)
            return 4;
        return 5;
    } else {
        if (gSunClock.spanAHour == 0)
            return 1;
        if (gSunClock.spanBHour == 0)
            return 3;
        return 2;
    }
}
