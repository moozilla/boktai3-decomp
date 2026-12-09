#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gHresvelgrSecondaryModeHandlers[])(struct HresvelgrTravelActor *);

void Hresvelgr_SelectNextBehavior(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateSecondaryMode(struct HresvelgrTravelActor *actor)
{
    gHresvelgrSecondaryModeHandlers[actor->actionIndex](actor);
    Hresvelgr_SelectNextBehavior(actor);
}
