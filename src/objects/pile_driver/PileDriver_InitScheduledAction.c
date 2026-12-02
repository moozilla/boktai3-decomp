#include "objects/pile_driver/pile_driver_schedule.h"
void PileDriver_InitScheduledAction(struct PileDriver *panel)
{
    switch (panel->resourceIndex) {
        case 0:
            panel->scheduledEffect = 0;
            panel->scheduledAction = PileDriver_TickHazardSpawner;
            panel->scheduledInterval = 600;
            break;
        case 1:
            panel->scheduledEffect = Hresvelgr_CreateShotPool(panel->resourceId, 10, 30);
            panel->scheduledAction = PileDriver_TickAngleBurst;
            panel->scheduledInterval = 600;
            break;
        case 2:
            panel->scheduledEffect = SceneEffect_CreateMovingTask(panel->resourceId, &panel->origin);
            panel->scheduledAction = PileDriver_TickHandleActionB;
            panel->scheduledInterval = 600;
            break;
        case 3:
            panel->scheduledEffect = NidhoggrEffect_Create(panel->resourceId, (s16)panel->parameter);
            panel->scheduledAction = PileDriver_TickHandlePosition;
            panel->scheduledInterval = 360;
            break;
        case 4:
            panel->scheduledEffect = SceneEffect_CreateEntryTask(panel->resourceId, &panel->origin);
            panel->scheduledAction = PileDriver_TickHandleActionA;
            panel->scheduledInterval = 600;
            break;
        default:
            panel->scheduledAction = 0;
            break;
    }
}
