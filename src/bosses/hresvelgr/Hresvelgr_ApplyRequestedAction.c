#include "bosses/hresvelgr/hresvelgr_travel.h"

void Hresvelgr_UpdateTargetMotion(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateAlternatingMotion(struct HresvelgrTravelActor *, s32);
void ActorAction_UpdateDirectionalAnimation(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateRecoilBurstPhase(struct HresvelgrTravelActor *, s32);
void Hresvelgr_UpdateBurstPhase(struct HresvelgrTravelActor *, s32);
void Hresvelgr_UpdateAdjacentRecoilBurstPhase(struct HresvelgrTravelActor *, s32);
void Hresvelgr_UpdateAdjacentBurstPhase(struct HresvelgrTravelActor *, s32);
void Hresvelgr_UpdateRandomBurstPhase(struct HresvelgrTravelActor *, s32);
void Hresvelgr_UpdateAdjacentRandomBurstPhase(struct HresvelgrTravelActor *, s32);
void Hresvelgr_UpdateRandomVolleyPhase(struct HresvelgrTravelActor *, s32);
void Hresvelgr_UpdateAlternatingVolley(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateRecoveryPhase(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateFacingActionPhase(struct HresvelgrTravelActor *);
void Hresvelgr_PlaySideTargetSequence(struct HresvelgrTravelActor *);
void OffsetActor_PlayTargetSequence(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateTurningCharge(struct HresvelgrTravelActor *);
void Hresvelgr_UpdatePlayerRelease(struct HresvelgrTravelActor *, u32);
void OffsetActor_PlayBoundarySequence(struct HresvelgrTravelActor *);
void Hresvelgr_PlayDelayedReposition(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateAlternatingOrbit(struct HresvelgrTravelActor *, int);
void Hresvelgr_PlayAscentSequence(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateBoundaryBarrage(struct HresvelgrTravelActor *, u32);
void Hresvelgr_PlayDescent(void *, int);
void Hresvelgr_PlayTargetedTravel(struct HresvelgrTravelActor *);
void Hresvelgr_PlayNearestPointTravel(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateGroundSlam(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateHazardVisit(struct HresvelgrTravelActor *);
void Hresvelgr_OnActionTwentyEight(void *);
void Hresvelgr_BeginRestAnimation(void *);
void Hresvelgr_UpdateRandomAnimation(struct HresvelgrTravelActor *, u32);
void Hresvelgr_UpdateRisingProjectile(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateMotionPhase(void *);
void Hresvelgr_EmitRandomMotionBurst(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateOscillatingMotionBurst(struct HresvelgrTravelActor *, s32);
void Hresvelgr_UpdateTimedPose(struct HresvelgrTravelActor *);
void ActorReaction_BeginCollisionPhase(struct HresvelgrTravelActor *);
void Hresvelgr_UpdateFlaggedMotionBurst(struct HresvelgrTravelActor *, s32);
void Hresvelgr_PlayDefeatSequence(void *);
static void (*sHresvelgrReactionHandlers[])() = {
    NULL,
    Hresvelgr_UpdateTargetMotion,
    Hresvelgr_UpdateAlternatingMotion,
    ActorAction_UpdateDirectionalAnimation,
    Hresvelgr_UpdateRecoilBurstPhase,
    Hresvelgr_UpdateBurstPhase,
    Hresvelgr_UpdateAdjacentRecoilBurstPhase,
    Hresvelgr_UpdateAdjacentBurstPhase,
    Hresvelgr_UpdateRandomBurstPhase,
    Hresvelgr_UpdateAdjacentRandomBurstPhase,
    Hresvelgr_UpdateRandomVolleyPhase,
    Hresvelgr_UpdateAlternatingVolley,
    Hresvelgr_UpdateRecoveryPhase,
    Hresvelgr_UpdateFacingActionPhase,
    Hresvelgr_PlaySideTargetSequence,
    OffsetActor_PlayTargetSequence,
    Hresvelgr_UpdateTurningCharge,
    Hresvelgr_UpdatePlayerRelease,
    OffsetActor_PlayBoundarySequence,
    Hresvelgr_PlayDelayedReposition,
    Hresvelgr_UpdateAlternatingOrbit,
    Hresvelgr_PlayAscentSequence,
    Hresvelgr_UpdateBoundaryBarrage,
    Hresvelgr_PlayDescent,
    Hresvelgr_PlayTargetedTravel,
    Hresvelgr_PlayNearestPointTravel,
    Hresvelgr_UpdateGroundSlam,
    Hresvelgr_UpdateHazardVisit,
    Hresvelgr_OnActionTwentyEight,
    Hresvelgr_BeginRestAnimation,
    Hresvelgr_UpdateRandomAnimation,
    Hresvelgr_UpdateRisingProjectile,
    Hresvelgr_UpdateMotionPhase,
    Hresvelgr_EmitRandomMotionBurst,
    Hresvelgr_UpdateOscillatingMotionBurst,
    Hresvelgr_UpdateTimedPose,
    ActorReaction_BeginCollisionPhase,
    Hresvelgr_UpdateFlaggedMotionBurst,
    Hresvelgr_PlayDefeatSequence,
};

u32 Hresvelgr_ApplyRequestedAction(struct HresvelgrTravelActor *actor)
{
    if (actor->requestedAnimation < 1 || actor->requestedAnimation > 39)
        return 0;
    Hresvelgr_StartReaction(actor, sHresvelgrReactionHandlers[actor->requestedAnimation],
                            actor->requestedAnimation);
    return 1;
}
