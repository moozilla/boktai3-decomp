#include "objects/pile_driver/pile_driver_schedule.h"
void PileDriver_TickHandlePosition(struct PileDriver *panel)
{
    if (++panel->scheduledFrame >= panel->scheduledInterval) {
        Math_Atan2(gGameState->positionX - panel->origin.x,
                   gGameState->positionZ - panel->origin.z);
        Nidhoggr_CreateOwnedSeekingEffect(panel->scheduledEffect, &panel->origin, &gPileDriverSeekingEffectOffset);
        panel->scheduledStep = 0;
        panel->scheduledFrame = 0;
    }
}
