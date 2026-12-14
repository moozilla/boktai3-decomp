#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_UpdateRecoveryBurstThenResume(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    if (Hresvelgr_ConsumeActionEntry(actor))
        Hresvelgr_SetActionAnimation(actor, HRESVELGR_MOVE_OSCILLATING_MOTION_BURST);
    if (actor->finished) {
        Hresvelgr_StartAction(actor, 0, 0, self->savedPhase);
        self->behaviorFinished = 1;
        self->recoveryFrames = 60;
    }
    actor->actionTimer++;
}
