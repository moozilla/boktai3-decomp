#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
void Hresvelgr_UpdateRecoveryBurstThenResume(void *);
void Hresvelgr_UpdateTimedPoseThenResume(void *);
void Hresvelgr_UpdateRestart(void *);
void Hresvelgr_WaitThenChangeBehavior(void *);
void Hresvelgr_UpdateFlaggedBurstThenResume(void *);
void Hresvelgr_BeginDefeatAnimation(void *);
static void *sHresvelgrSecondaryBehaviorHandlers[] = {
    Hresvelgr_UpdateRecoveryBurstThenResume,
    Hresvelgr_UpdateTimedPoseThenResume,
    Hresvelgr_UpdateRestart,
    Hresvelgr_WaitThenChangeBehavior,
    Hresvelgr_UpdateFlaggedBurstThenResume,
    Hresvelgr_BeginDefeatAnimation,
};
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_UpdateSecondaryBehavior(struct HresvelgrTravelActor *p)
{
    p->behaviorFinished = 0;
    Callback_InvokeActor(p, sHresvelgrSecondaryBehaviorHandlers[p->base.actionPhase]);
}
