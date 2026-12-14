#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_UpdateTimedPoseThenResume(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    if (Hresvelgr_ConsumeActionEntry(actor))
        Hresvelgr_SetActionAnimation(actor, HRESVELGR_MOVE_TIMED_POSE);
    if (actor->base.actionFinished) {
        Hresvelgr_StartAction(actor, 0, 0, self->savedPhase);
        self->behaviorFinished = 1;
    }
    actor->base.actionTimer++;
}
