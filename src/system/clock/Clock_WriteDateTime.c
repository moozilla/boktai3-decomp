#include "global.h"
#include "system/clock/rtc_date_time.h"
#include "gba/io_reg.h"
// Encodes date and weekday and time to BCD and writes them to the RTC with interrupts off retrying up to 5 times while solar measurement is paused; call
u8 Clock_EncodeBcd(u8);
u8 Clock_CalculateWeekday(s32, s32, s32);
void Solar_PauseMeasurement(void);
void Solar_ResumeMeasurement(void);
void Clock_WaitCycles(s32);
void Clock_BeginRtcAccess(void);
void Clock_EndRtcAccess(void);
u8 Rtc_WriteDateTime(void *);
u32 Clock_WriteDateTime(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f)
{
    u32 result;
    int i;
    gRtcDateTime.year = Clock_EncodeBcd(a + 0x30);
    gRtcDateTime.month = Clock_EncodeBcd(b);
    gRtcDateTime.day = Clock_EncodeBcd(c);
    gRtcDateTime.weekday = Clock_CalculateWeekday(a, b, c);
    gRtcDateTime.hour = Clock_EncodeBcd(d);
    gRtcDateTime.minute = Clock_EncodeBcd(e);
    gRtcDateTime.second = Clock_EncodeBcd(f);
    gRtcDateTime.status = 0;
    result = 0;
    Solar_PauseMeasurement();
    for (i = 0; i < 5; i++) {
        u16 old;
        REG_IME = 0;
        old = REG_IE;
        REG_IE = 0;
        Clock_BeginRtcAccess();
        result = Rtc_WriteDateTime(&gRtcDateTime);
        Clock_EndRtcAccess();
        REG_IE = old;
        REG_IME = 1;
        if (result == 1)
            break;
        Clock_WaitCycles(200);
    }
    Solar_ResumeMeasurement();
    return result;
}
