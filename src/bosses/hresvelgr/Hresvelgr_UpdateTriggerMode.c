#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_UpdateTriggerBehavior(struct HresvelgrTravelActor *);
static void (*sHresvelgrTriggerModeHandlers[])(struct HresvelgrTravelActor *) = {
    Hresvelgr_UpdateTriggerBehavior,
};

void Hresvelgr_UpdateTriggerMode(struct HresvelgrTravelActor *actor)
{
    sHresvelgrTriggerModeHandlers[actor->base.actionIndex](actor);
}
