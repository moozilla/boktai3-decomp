#ifndef GUARD_INCLUDE_SYSTEM_CLOCK_SOLAR_TIME_CONTEXT_H
#define GUARD_INCLUDE_SYSTEM_CLOCK_SOLAR_TIME_CONTEXT_H

#include "global.h"

struct SolarTimeContext {
    double sunriseDate;
    double transitDate;
    double sunsetDate;
    double sunriseFraction;
    double transitFraction;
    double sunsetFraction;
    double localDayStart;
    double nextLocalDayStart;
    double localMidpoint;
    double siderealDayStart;
    double siderealDayEnd;
    double siderealMidpoint;

    s32 sunriseDayAdvanced;
    s32 sunriseDayRewound;
    s32 sunsetDayAdvanced;
    s32 sunsetDayRewound;
};

typedef char SolarTimeContextSizeCheck[sizeof(struct SolarTimeContext) == 0x70 ? 1 : -1];

#endif
