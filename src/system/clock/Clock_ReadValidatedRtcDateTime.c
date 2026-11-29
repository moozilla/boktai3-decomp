#include "global.h"
#include "gba/io_reg.h"
#include "system/clock/rtc_date_time.h"
void Solar_PauseMeasurement(void);
void Solar_ResumeMeasurement(void);
void Clock_WaitCycles(s32);
void Clock_BeginRtcAccess(void);
void Clock_EndRtcAccess(void);
u32 Rtc_ReadDateTime(void *);
u32 Clock_ReadValidatedRtcDateTime(void)
{
    u32 status = 0;
    s32 i;

    Solar_PauseMeasurement();
    for (i = 0; i < 5; i++) {
        u16 old;
        REG_IME = 0;
        old = REG_IE;
        REG_IE = 0;
        Clock_BeginRtcAccess();
        status = (u8)Rtc_ReadDateTime(&gRtcDateTime);
        Clock_EndRtcAccess();
        REG_IE = old;
        REG_IME = 1;
        if (status == 1)
            break;
        Clock_WaitCycles(200);
    }
    Solar_ResumeMeasurement();
    if (status == 1) {
        if ((gRtcDateTime.year & 0xf0) > 0x9f || (0xf & gRtcDateTime.year) > 9) {
            status = -2;
            gRtcDateTime.year = 0;
        }
        if (gRtcDateTime.month < 0x01 || gRtcDateTime.month > 0x12 ||
            (0xf & gRtcDateTime.month) > 9) {
            status = -3;
            gRtcDateTime.month = 1;
        }
        if (gRtcDateTime.day < 0x01 || gRtcDateTime.day > 0x31 || (0xf & gRtcDateTime.day) > 9) {
            status = -4;
            gRtcDateTime.day = 1;
        }
        if (gRtcDateTime.weekday == 7) {
            status = -5;
            gRtcDateTime.weekday = 0;
        }
        if (gRtcDateTime.hour > 0x23 || (0xf & gRtcDateTime.hour) > 9) {
            status = -6;
            gRtcDateTime.hour = 0;
        }
        if (gRtcDateTime.minute > 0x5f || (0xf & gRtcDateTime.minute) > 9) {
            status = -7;
            gRtcDateTime.minute = 0;
        }
        if (gRtcDateTime.second > 0x5f || (0xf & gRtcDateTime.second) > 9) {
            status = -8;
            gRtcDateTime.second = 0;
        }
    }
    return status;
}
