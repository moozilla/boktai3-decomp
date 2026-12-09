#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "bosses/hresvelgr/offset_actor_layout.h"

void Hresvelgr_UpdateSecondaryBehavior(struct OffsetActor *);
static void (*sHresvelgrSecondaryModeHandlers[])() = {
    Hresvelgr_UpdateSecondaryBehavior,
};

void Hresvelgr_SelectNextBehavior(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateSecondaryMode(struct HresvelgrTravelActor *actor)
{
    sHresvelgrSecondaryModeHandlers[actor->actionIndex](actor);
    Hresvelgr_SelectNextBehavior(actor);
}
