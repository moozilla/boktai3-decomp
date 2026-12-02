#include "objects/pile_driver/pile_driver_schedule.h"
void PileDriver_RunScheduledAction(struct PileDriver *panel)
{
    if (panel->scheduledAction)
        Callback_InvokeActor(panel, panel->scheduledAction);
}
