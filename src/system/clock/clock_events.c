#include "system/clock/clock_events.h"

void ClockEvents_RunScript(struct ClockEvents *clock, s32 event)
{
    struct ClockEventArguments args;
    args.count = 1;
    args.values = &event;
    if (clock->procedure)
        Script_Call(clock->procedure, &args);
}

static inline int ClockEvents_Distance(int seconds, int eventTime)
{
    int difference = seconds < eventTime ? eventTime - seconds : seconds - eventTime;
    if (difference >= 43200)
        difference -= 86400;
    if (difference < 0)
        return -difference;
    return difference;
}

int ClockEvents_Update(struct ClockEvents *clock)
{
    clock->frame++;
    if (clock->frame > 59) {
        clock->frame = 0;
    } else {
        int eventTime, limit;

        clock->hour = SunClock_GetBaseHour();
        clock->minute = SunClock_GetBaseMinute();
        clock->second = SunClock_GetSecond();
        clock->seconds = clock->hour * 3600 + clock->minute * 60 + clock->second;
        if (ClockEvents_Distance(clock->seconds, 43230) <= 30) {
            if (clock->armed[0]) {
                clock->armed[0] = 0;
                ClockEvents_RunScript(clock, 0);
            }
        } else {
            clock->armed[0] = 1;
        }
        eventTime = gSunClock.hourA * 3600 + gSunClock.minuteA * 60;
        limit = clock->window;
        if (ClockEvents_Distance(clock->seconds, eventTime) <= limit) {
            if (clock->armed[1]) {
                clock->armed[1] = 0;
                ClockEvents_RunScript(clock, 1);
            }
        } else {
            clock->armed[1] = 1;
        }
        eventTime = gSunClock.hourB * 3600 + gSunClock.minuteB * 60;
        limit = clock->window;
        if (ClockEvents_Distance(clock->seconds, eventTime) <= limit) {
            if (clock->armed[2]) {
                clock->armed[2] = 0;
                ClockEvents_RunScript(clock, 2);
            }
        } else {
            clock->armed[2] = 1;
        }
    }
    return 0;
}

u32 ClockEvents_Destroy(void)
{
    return 0;
}

int ClockEvents_Initialize(struct ClockEvents *clock)
{
    int i;
    clock->hour = SunClock_GetBaseHour();
    clock->minute = SunClock_GetBaseMinute();
    clock->second = SunClock_GetSecond();
    clock->seconds = clock->hour * 3600 + clock->minute * 60 + clock->second;
    clock->window = Script_GetKeywordValue('d', 60);
    clock->procedure = Script_GetKeywordValue('p', 0);
    for (i = 0; i < 4; i++)
        clock->armed[i] = 1;
    clock->frame = 0;
    return 0;
}

struct ClockEvents *ClockEvents_Create(void)
{
    struct ClockEvents *clock;
    clock = Task_Create(8, sizeof(struct ClockEvents));
    if (clock != 0) {
        Task_SetCallbacks(clock, (void (*)(void *))ClockEvents_Update,
                          (void (*)(void *))ClockEvents_Destroy);
        if (ClockEvents_Initialize(clock) < 0) {
            Task_Kill(clock);
            return 0;
        }
    }
    return clock;
}
