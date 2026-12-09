#include "objects/pile_driver/pile_driver_schedule.h"
#include "scene/collision/contact_position.h"
static const struct ContactPosition sSeekingEffectOffset = {0, 0x100, 0};
void PileDriver_TickHandlePosition(struct PileDriver *panel)
{
    if (++panel->scheduledFrame >= panel->scheduledInterval) {
        Math_Atan2(gGameState->positionX - panel->origin.x,
                   gGameState->positionZ - panel->origin.z);
        Nidhoggr_CreateOwnedSeekingEffect(panel->scheduledEffect, &panel->origin,
                                          &sSeekingEffectOffset);
        panel->scheduledStep = 0;
        panel->scheduledFrame = 0;
    }
}
