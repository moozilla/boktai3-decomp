#include "objects/pile_driver/pile_driver_schedule.h"
void PileDriver_TickHandleActionA(struct PileDriver *panel)
{
    if (++panel->scheduledFrame >= panel->scheduledInterval) {
        SceneBurstEmitter_RequestCleanup(panel->scheduledEffect);
        panel->scheduledStep = 0;
        panel->scheduledFrame = 0;
    }
}
