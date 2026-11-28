#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gUnk_08611DF4[])(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateTriggerBehavior(struct HresvelgrTravelActor *actor)
{
    gUnk_08611DF4[actor->actionPhase](actor);
}
