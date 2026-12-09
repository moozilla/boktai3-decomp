#include "global.h"
#include "bosses/hresvelgr/offset_actor_layout.h"
void OffsetActor_UpdateFacingWait(void *);
void Hresvelgr_UpdateActionTwoRequest(void *);
void OffsetActor_UpdateAnimationSequence(void *);
void OffsetActor_UpdateExtendedAnimationSequence(void *);
void Hresvelgr_UpdateTerrainManeuver(void *);
void OffsetActor_UpdateRepeatedAnimation(void *);
void ActorAction_PlayDescentSequence(void *);
void ActorAction_PlayTetherSequence(void *);
void Hresvelgr_UpdateRepeatedCharge(void *);
void Hresvelgr_UpdateOpeningAttackCycle(void *);
void Hresvelgr_UpdateAttackCycle(void *);
void Hresvelgr_UpdateActionTwentySevenRequest(void *);
static void *sHresvelgrPrimaryBehaviorHandlers[] = {
    OffsetActor_UpdateFacingWait,        Hresvelgr_UpdateActionTwoRequest,
    OffsetActor_UpdateAnimationSequence, OffsetActor_UpdateExtendedAnimationSequence,
    Hresvelgr_UpdateTerrainManeuver,     OffsetActor_UpdateRepeatedAnimation,
    ActorAction_PlayDescentSequence,     ActorAction_PlayTetherSequence,
    Hresvelgr_UpdateRepeatedCharge,      Hresvelgr_UpdateOpeningAttackCycle,
    Hresvelgr_UpdateAttackCycle,         Hresvelgr_UpdateActionTwentySevenRequest,
};
s32 Callback_InvokeActor(void *, void *);
void Hresvelgr_SelectNextBehavior(void *);
void Hresvelgr_UpdatePrimaryBehavior(struct OffsetActor *p)
{
    p->ready = 0;
    Callback_InvokeActor(p, sHresvelgrPrimaryBehaviorHandlers[p->behavior]);
    Hresvelgr_SelectNextBehavior(p);
}
