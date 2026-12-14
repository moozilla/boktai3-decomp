#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_UpdateActiveMode(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateSecondaryMode(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateTriggerMode(struct HresvelgrTravelActor *);
static void (*sHresvelgrBehaviorModeHandlers[])(struct HresvelgrTravelActor *) = {
    Hresvelgr_UpdateActiveMode,
    Hresvelgr_UpdateSecondaryMode,
    Hresvelgr_UpdateTriggerMode,
};

void Hresvelgr_UpdateBehaviorMode(struct HresvelgrTravelActor *actor)
{
    actor->base.stepFlags = 0;
    sHresvelgrBehaviorModeHandlers[actor->base.actionMode](actor);
}
