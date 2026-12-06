#include "global.h"
#include "engine/ram.h"
void Solar_InitControllerState(void *);
void Solar_ResetDailyExposureIfNewDay(void *);
u32 Solar_InitController(void *p)
{
    Solar_InitControllerState(p);
    Solar_ResetDailyExposureIfNewDay(p);
    gSolarController = p;
    return 0;
}
