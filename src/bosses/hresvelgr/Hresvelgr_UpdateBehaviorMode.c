#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gHresvelgrBehaviorModeHandlers[])(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateBehaviorMode(struct HresvelgrTravelActor *actor)
{
    actor->behaviorFlags = 0;
    gHresvelgrBehaviorModeHandlers[actor->actionMode](actor);
}
