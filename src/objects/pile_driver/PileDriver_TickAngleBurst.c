#include "objects/pile_driver/pile_driver_schedule.h"
void PileDriver_TickAngleBurst(struct PileDriver *panel)
{
    if (panel->scheduledFrame < panel->scheduledInterval) {
        if (++panel->scheduledFrame >= panel->scheduledInterval) {
            u32 angle = Math_Atan2(gGameState->positionX - panel->origin.x,
                                   gGameState->positionZ - panel->origin.z) -
                        32;
            u16 *destination = &panel->scheduledAngle;
            *destination = angle & 255;
            panel->scheduledStep = 0;
        }
    } else {
        if (panel->scheduledStep == 0)
            Sound_PlaySong(994);
        if (panel->scheduledStep <= 4) {
            DirectionBurst_Emit(&panel->origin, panel->scheduledAngle, 12, 100);
            panel->scheduledAngle = (panel->scheduledAngle + 16) & 255;
            panel->scheduledStep++;
        } else
            panel->scheduledFrame = 0;
    }
}
