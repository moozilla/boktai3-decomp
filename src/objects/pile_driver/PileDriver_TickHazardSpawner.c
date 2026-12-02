#include "objects/pile_driver/pile_driver_schedule.h"
void PileDriver_TickHazardSpawner(struct PileDriver *panel)
{
    if (++panel->scheduledFrame >= panel->scheduledInterval) {
        struct ContactPackedVector position;
        position.x = gGameState->positionX;
        position.y = gGameState->positionY;
        position.z = gGameState->positionZ;
        AnimatedHazard_Create(&position, panel->resourceId, 30);
        panel->scheduledStep = 0;
        panel->scheduledFrame = 0;
    }
}
