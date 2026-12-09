#include "global.h"
#include "npc/story_character/state_actor.h"

void SceneActorAnimation_UpdateDirectionalCallback(struct StateActor *);
void SceneActorAnimation_UpdateEightDirectionCallback(struct StateActor *);
void SceneActorAnimation_TransitionVariant(struct StateActor *, int);
void SceneActorAnimation_UpdateChargeApproach(struct StateActor *, int);
void SceneActorAnimation_UpdateLungeAttack(struct StateActor *, int);
void SceneActorAnimation_UpdateHomingLunge(struct StateActor *, int);
void SceneActorAnimation_UpdateRecoilSlide(struct StateActor *, int);
void SceneActorAnimation_UpdateChargeSlide(struct StateActor *, int);
void SceneActorAnimation_UpdatePlayerGrab(struct StateActor *, int);
void SceneActorAnimation_UpdateSwingLight(struct StateActor *);
void SceneActorAnimation_UpdateSwingHeavy(struct StateActor *);
void SceneActorAnimation_UpdateChargeShotRelease(struct StateActor *, int);
void SceneActorAnimation_UpdateImpactHazard(struct StateActor *, s32);
void SceneActorAnimation_UpdateImpactFinish(struct StateActor *, int);
void SceneActorAnimation_ResetActionState(struct StateActor *);
void SceneActorAnimation_UpdateImpactRelease(struct StateActor *);
void SceneActorAnimation_UpdateFlashWindup(struct StateActor *, int);
void SceneActorAnimation_UpdateFlashPulse(struct StateActor *, int);
void SceneActorAnimation_UpdateFlashAlternating(struct StateActor *, int);
void SceneActors_UpdateRouteProjectileAttack(struct StateActor *, int);
void SceneActors_UpdateTravelProjectileAttack(struct StateActor *, int);
void SceneActors_UpdateShrinkingReaction(struct StateActor *);
void SceneActors_UpdateKnockbackReaction(struct StateActor *, int);
void Count_UpdateSwayReaction(void *, int);
void SceneActors_UpdateDeathReaction(void *);
void SceneActors_UpdateStationaryReaction(struct StateActor *);
void SceneActors_UpdateDirectionalTurn(struct StateActor *);
void SceneActors_UpdateEightDirectionTurn(struct StateActor *);
void SceneActors_UpdateContractingShake(struct StateActor *, int);
void SceneActors_UpdateExpandingShake(struct StateActor *, int);
void SceneActors_UpdateHazardAttack(struct StateActor *, int);
void SceneActors_UpdateRestPose(struct StateActor *);
void SceneActors_UpdateReleasePose(struct StateActor *);
void SceneActors_UpdateSpecialPose(struct StateActor *);
void SceneActors_UpdateAnchoredReaction(struct StateActor *);
void SceneActors_UpdateUnmirroredReaction(struct StateActor *);
void SceneActors_UpdateBlinkReaction(struct StateActor *, int);
void SceneActorAnimation_UpdateFlashAlternatingRepeat(struct StateActor *, int);
void SceneActors_UpdateSwarmAttack(struct StateActor *, int);
static void (*sSceneActorEnterActionHandlers[])() = {
    NULL,
    SceneActorAnimation_UpdateDirectionalCallback,
    SceneActorAnimation_UpdateEightDirectionCallback,
    SceneActorAnimation_TransitionVariant,
    SceneActorAnimation_UpdateChargeApproach,
    SceneActorAnimation_UpdateLungeAttack,
    SceneActorAnimation_UpdateHomingLunge,
    SceneActorAnimation_UpdateRecoilSlide,
    SceneActorAnimation_UpdateChargeSlide,
    SceneActorAnimation_UpdatePlayerGrab,
    SceneActorAnimation_UpdateSwingLight,
    SceneActorAnimation_UpdateSwingHeavy,
    SceneActorAnimation_UpdateChargeShotRelease,
    SceneActorAnimation_UpdateImpactHazard,
    SceneActorAnimation_UpdateImpactFinish,
    SceneActorAnimation_ResetActionState,
    SceneActorAnimation_UpdateImpactRelease,
    SceneActorAnimation_UpdateFlashWindup,
    SceneActorAnimation_UpdateFlashPulse,
    SceneActorAnimation_UpdateFlashAlternating,
    SceneActors_UpdateRouteProjectileAttack,
    SceneActors_UpdateTravelProjectileAttack,
    SceneActors_UpdateShrinkingReaction,
    SceneActors_UpdateKnockbackReaction,
    Count_UpdateSwayReaction,
    SceneActors_UpdateDeathReaction,
    SceneActors_UpdateStationaryReaction,
    SceneActors_UpdateDirectionalTurn,
    SceneActors_UpdateEightDirectionTurn,
    SceneActors_UpdateContractingShake,
    SceneActors_UpdateExpandingShake,
    SceneActors_UpdateHazardAttack,
    SceneActors_UpdateRestPose,
    SceneActors_UpdateReleasePose,
    SceneActors_UpdateSpecialPose,
    SceneActors_UpdateAnchoredReaction,
    SceneActors_UpdateUnmirroredReaction,
    SceneActors_UpdateBlinkReaction,
    SceneActorAnimation_UpdateFlashAlternatingRepeat,
    SceneActors_UpdateSwarmAttack,
};

u32 SceneActors_TryApplyRequestedState(struct StateActor *p)
{
    if ((u8)(p->actionAnimation - 1) > 39)
        return 0;
    SceneActorState_EnterAction(p, sSceneActorEnterActionHandlers[p->actionAnimation],
                                p->actionAnimation);
    return 1;
}
