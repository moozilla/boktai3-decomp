#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_OnActionTwentyEight(struct HresvelgrTravelActor *actor)
{
    if (actor->changed)
        actor->changed = 0;
    actor->motionX = 0;
    actor->motionY = 0;
    actor->motionZ = 0;
    actor->motionW = 0;
    Hresvelgr_SetFlags(actor, 0x1c);
}
