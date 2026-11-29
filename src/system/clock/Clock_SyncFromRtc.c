#include "global.h"
#include "system/clock/rtc_date_time.h"
s32 Clock_ReadValidatedRtcDateTime(void);
u16 Clock_DecodeBcd(u8);
void SunClock_SetDateTime(u32, u32, u32, u32, u32, u32, u32);
s32 Clock_SyncFromRtc(void)
{
    s32 result = Clock_ReadValidatedRtcDateTime();
    if (result == 1) {
        u32 year, month, day, hour, minute, second;
        year = Clock_DecodeBcd(gRtcDateTime.year) + 2000;
        month = Clock_DecodeBcd(gRtcDateTime.month);
        day = Clock_DecodeBcd(gRtcDateTime.day);
        hour = Clock_DecodeBcd(gRtcDateTime.hour);
        minute = Clock_DecodeBcd(gRtcDateTime.minute);
        second = Clock_DecodeBcd(gRtcDateTime.second);
        SunClock_SetDateTime(year, month, day, hour, minute, second, 0);
    }
    return result;
}
