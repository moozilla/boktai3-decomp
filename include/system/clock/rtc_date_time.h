#ifndef GUARD_SYSTEM_CLOCK_RTC_DATE_TIME_H
#define GUARD_SYSTEM_CLOCK_RTC_DATE_TIME_H

#include "global.h"

/* The BCD date and time exchanged with the cartridge clock. */
struct RtcDateTime {
    u8 year, month, day, weekday;
    u8 hour, minute, second;
    u8 status;
};

/* 0x03005460 */
extern struct RtcDateTime gRtcDateTime;

#endif
