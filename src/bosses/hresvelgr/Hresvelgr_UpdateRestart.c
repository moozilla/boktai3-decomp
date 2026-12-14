#include "global.h"
#include "debug.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_UpdateRestart(struct HresvelgrTravelActor *actor)
{
    struct HresvelgrTravelActor *self = actor;
    if (Hresvelgr_ConsumeActionEntry(actor)) {
        DEBUG_PRINT();
    }
    if (actor->base.actionFinished) {
        Hresvelgr_SetAction(actor, 0, 0, self->savedPhase);
        Hresvelgr_SetReaction(actor, self->savedCallback, self->savedAnimation);
        actor->base.stepFlags |= HRESVELGR_STEP_SKIP_MOVE;
    }
}
