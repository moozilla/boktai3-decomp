#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gUnk_08611E08[])(struct HresvelgrTravelActor *);

void Hresvelgr_SelectNextBehavior(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateSecondaryMode(struct HresvelgrTravelActor *actor)
{
    gUnk_08611E08[actor->actionIndex](actor);
    Hresvelgr_SelectNextBehavior(actor);
}
