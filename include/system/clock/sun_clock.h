#ifndef GUARD_SUN_CLOCK_H
#define GUARD_SUN_CLOCK_H

#include "global.h"
#include "system/clock/sun_clock_state.h"
#include "engine/ram.h"
#include "engine/runtime.h"

u32 SunClock_GetBaseHour(void);
u32 SunClock_GetBaseMinute(void);
u32 SunClock_GetSecond(void);
s32 Div(s32, s32);
u8 SunClock_GetPhase(void);
s32 Clock_SyncFromRtc(void);
static inline void SunClock_Update(void)
{
    struct SunClock *c = &gSunClock;
    s32 bh, bm, ah, am, t;
    bh = c->hourB - c->baseHour;
    bm = c->minuteB - c->baseMinute;
    if (bh < 0)
        bh += 24;
    if (bm < 0) {
        if (bh > 0)
            bh--;
        else
            bh = 23;
        bm += 60;
    }
    ah = c->hourA - c->baseHour;
    am = c->minuteA - c->baseMinute;
    if (ah < 0)
        ah += 24;
    if (am < 0) {
        if (ah > 0)
            ah--;
        else
            ah = 23;
        am += 60;
    }
    c->spanBHour = bh;
    c->spanBMinute = bm;
    c->spanAHour = ah;
    c->spanAMinute = am;
    {
        s32 left;
        if ((u8)(c->phase - 1) <= 2)
            left = 60 - bm;
        else
            left = 60 - am;
        t = left << 6;
    }
    c->phase = SunClock_GetPhase();
    switch (c->phase) {
        case 0:
            c->level = Div(t, 60) >> 1;
            break;
        case 1:
            c->level = (Div(t, 60) >> 1) + 0x20;
            break;
        case 3:
            c->level = Div(t, 60);
            break;
        case 4:
            c->level = Div(t, 60);
            break;
        case 2:
        case 5:
            c->level = 0;
            break;
    }
}
/* 0x03005460 */
extern u8 gRtcDateTime
    [8]; /* RTC date/time bytes (BCD year, month, day, weekday, hour, minute, second) read and written by the Clock functions */

#endif
