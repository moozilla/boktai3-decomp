#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_UpdateHazardVisitBehavior(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    if (Hresvelgr_EnterVulnerableBehavior(self)) {
        Hresvelgr_SetActionAnimation(actor, HRESVELGR_MOVE_HAZARD_VISIT);
    }
    if (actor->finished)
        self->behaviorFinished = 1;
}
