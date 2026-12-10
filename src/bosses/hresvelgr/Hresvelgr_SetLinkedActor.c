#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_BindSolarRootManager(struct HresvelgrTravelActor *actor, void *hazards)
{
    actor->hazards = hazards;
}
