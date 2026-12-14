#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_UpdateSecondaryBehavior(struct HresvelgrTravelActor *);
static void (*sHresvelgrSecondaryModeHandlers[])() = {
    Hresvelgr_UpdateSecondaryBehavior,
};

void Hresvelgr_SelectNextBehavior(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateSecondaryMode(struct HresvelgrTravelActor *actor)
{
    sHresvelgrSecondaryModeHandlers[actor->base.actionIndex](actor);
    Hresvelgr_SelectNextBehavior(actor);
}
