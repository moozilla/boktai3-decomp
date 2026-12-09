#include "objects/pile_driver/pile_driver_schedule.h"
static const u8 sPileDriverSeekingEffectOffset[] = {0, 0, 0, 1, 0, 0, 0, 0};
void PileDriver_TickHandlePosition(struct PileDriver *panel)
{
    if (++panel->scheduledFrame >= panel->scheduledInterval) {
        Math_Atan2(gGameState->positionX - panel->origin.x,
                   gGameState->positionZ - panel->origin.z);
        Nidhoggr_CreateOwnedSeekingEffect(panel->scheduledEffect, &panel->origin,
                                          sPileDriverSeekingEffectOffset);
        panel->scheduledStep = 0;
        panel->scheduledFrame = 0;
    }
}
