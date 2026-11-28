#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gUnk_08611E0C[])(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateTriggerMode(struct HresvelgrTravelActor *actor)
{
    gUnk_08611E0C[actor->actionIndex](actor);
}
