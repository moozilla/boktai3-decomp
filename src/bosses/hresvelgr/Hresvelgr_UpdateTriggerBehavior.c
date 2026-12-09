#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gHresvelgrTriggerBehaviorHandlers[])(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateTriggerBehavior(struct HresvelgrTravelActor *actor)
{
    gHresvelgrTriggerBehaviorHandlers[actor->actionPhase](actor);
}
