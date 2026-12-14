#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_MoveHoldStill(struct HresvelgrTravelActor *actor)
{
    if (actor->base.actionChanged)
        actor->base.actionChanged = 0;
    actor->bodyHitDamage = 0;
    actor->lowerBodyHitDamage = 0;
    actor->bodyHitFlags = 0;
    actor->lowerBodyHitFlags = 0;
    Hresvelgr_SetFlags(actor, 0x1c);
}
