#include "global.h"
#include "bosses/hresvelgr/offset_actor_layout.h"
void ActorAction_FinishRecoveryAnimation(void *);
void HresvelgrState_Hold35(void *);
void HresvelgrState_Restart(void *);
void ActorAction_WaitThenChangeBehavior(void *);
void HresvelgrState_Hold37(void *);
void Hresvelgr_BeginLinkedAnimation(void *);
static void *sHresvelgrSecondaryBehaviorHandlers[] = {
    ActorAction_FinishRecoveryAnimation, HresvelgrState_Hold35, HresvelgrState_Restart,
    ActorAction_WaitThenChangeBehavior,  HresvelgrState_Hold37, Hresvelgr_BeginLinkedAnimation,
};
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_UpdateSecondaryBehavior(struct OffsetActor *p)
{
    p->ready = 0;
    Callback_InvokeActor(p, sHresvelgrSecondaryBehaviorHandlers[p->behavior]);
}
