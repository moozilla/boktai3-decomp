#include "bosses/hresvelgr/hresvelgr_travel.h"

extern void (*const gUnk_08611E10[])(struct HresvelgrTravelActor *);

void Hresvelgr_UpdateBehaviorMode(struct HresvelgrTravelActor *actor)
{
    actor->behaviorFlags = 0;
    gUnk_08611E10[actor->actionMode](actor);
}
