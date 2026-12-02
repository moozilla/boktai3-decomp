#include "objects/pile_driver/pile_driver_schedule.h"
void PileDriver_TickHandleActionB(struct PileDriver *panel)
{
    if (++panel->scheduledFrame >= panel->scheduledInterval) {
        SceneOrbitHazard_Activate(panel->scheduledEffect);
        panel->scheduledStep = 0;
        panel->scheduledFrame = 0;
    }
}
