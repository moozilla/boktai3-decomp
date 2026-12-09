#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gHresvelgrTriggerModeHandlers[])(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateTriggerMode(struct HresvelgrTravelActor *actor)
{
    gHresvelgrTriggerModeHandlers[actor->actionIndex](actor);
}
