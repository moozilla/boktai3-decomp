#include "bosses/hresvelgr/hresvelgr_travel.h"
void Hresvelgr_UpdateAlternatingHover(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    if (Hresvelgr_EnterVulnerableBehavior(self)) {
        Hresvelgr_SetActionAnimation(actor, HRESVELGR_MOVE_ALTERNATING_MOTION);
    }
    if (actor->base.actionFinished)
        self->behaviorFinished = 1;
}
