#ifndef GUARD_SYSTEM_CLOCK_SUN_CLOCK_STATE_H
#define GUARD_SYSTEM_CLOCK_SUN_CLOCK_STATE_H

#include "global.h"

/* SunClock.phase: SunClock_GetPhase's split of the day around sunrise and sunset. (guess) */
enum SunPhase {
    SUN_PHASE_PRE_SUNRISE,
    SUN_PHASE_POST_SUNRISE,
    SUN_PHASE_DAY,
    SUN_PHASE_PRE_SUNSET,
    SUN_PHASE_POST_SUNSET,
    SUN_PHASE_NIGHT,
};

/* Sun clock state at gSunClock: a base time, two times A and B, their
 * spans from the base, and the light phase/level derived from them. */
struct SunClock {
    u32 stamp;               /* 0x00: Clock_PackDate */
    u8 baseHour, baseMinute; /* 0x04 */
    u8 extra6, extra7;       /* 0x06: extra6 is the base second */
    u8 field8;               /* 0x08: Clock_CalculateWeekday */
    u8 usedFallbackDate; /* 1 after a failed RTC sync until the user sets a date */
    u8 hourA, minuteA;         /* 0x0A */
    u8 hourB, minuteB;         /* 0x0C */
    u8 phase;                  /* 0x0E */
    u8 level;                  /* 0x0F */
    u8 spanBHour, spanBMinute; /* 0x10: B - base */
    u8 spanAHour, spanAMinute; /* 0x12: A - base */
    u16 moonAgeTenths;         /* 0x14: tentative lunar age, in tenths of a day */
    u8 moonPhase;              /* 0x16: eight ranges of moonAgeTenths */
    u8 pad17;
    s32 sunriseSunsetArgs[3]; /* 0x18: arguments of Time_CalculateSunriseSunset */
};
/* 0x03005430 */
extern struct SunClock gSunClock;

#endif
