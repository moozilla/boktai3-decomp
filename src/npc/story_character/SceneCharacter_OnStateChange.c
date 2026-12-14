#include "npc/story_character/scene_character.h"

void Actor_OnHiddenIdleUpdate(void *unused, void *);
void Actor_OnIdleUpdate(void *unused, void *);
void Actor_UpdateWalkToPosition(void *unused, void *);
void Actor_UpdateTurnToAngle(void *unused, void *);
void Actor_OnDescendingFadeUpdate(void *unused, void *, int ticks);
void Actor_OnRisingFadeUpdate(void *unused, void *, int ticks);
void Actor_OnConfiguredAnimationUpdate(void *unused, void *);
void Actor_OnPathFollowUpdate(void *unused, void *);
void Actor_UpdateTargetFacing(void *, void *);
void Actor_OnTimedIdleUpdate(void *unused, void *, int ticks);
void Actor_UpdateNavigationWalk(void *unused, void *);
void Actor_UpdateNavigationStep(void *unused, void *);
void SceneActorAnimation_UpdateRouteWalk(void *unused, void *);
void Actor_UpdateRunToPosition(void *unused, void *);
void StoryCharacter_SimpleStep(void *context, void *);
void SceneCharacter_FaceSceneTarget(void *a, void *b);
void SceneCharacter_UpdateContinuousBlink(void *context, void *);
void SceneCharacter_UpdateSlowingBlink(void *context, void *);
void SceneCharacter_UpdateAcceleratingBlink(void *context, void *, u32 tick);
void StoryCharacter_StartKind9Or10Animation4(u32 ctx, struct SceneActor *p);
void StoryCharacter_StartKind9Or10Animation2(u32 ctx, void *);
void StoryCharacter_StartKind9Animation6Then5(u32 ctx, void *);
void Actor_UpdateKindNineteenEntryFour(u32 a, void *);
void Actor_UpdateKindNineteenEntrySix(u32 a, void *);
void Actor_UpdateKindNineteenEntrySeven(u32 a, void *);
void Actor_UpdateKindTwentyPairEntryFour(u32 a, void *);
void Actor_UpdateKindFourEntryFour(u32 a, void *);
void Actor_UpdateKindFourEntryFourFlagsTwo(u32 a, void *);
void Actor_UpdateKindFourEntryFive(u32 a, void *);
void Actor_UpdateKindFourEntryFiveFlagsSix(u32 a, void *);
void Actor_BeginKindFourEntrySix(void *unused, void *);
void Actor_UpdateKindFourEntrySeven(u32 a, void *);
void StoryCharacter_UpdateTwoStageAnimation(u32 a, void *);
void Actor_UpdateKindFourEntryTen(u32 a, void *);
void Actor_UpdateKindFiveEntryFour(u32 a, void *);
void Actor_UpdateKindFiveEntryFourFlagsSix(u32 a, void *);
void Actor_UpdateKindFiveEntryFive(u32 a, void *);
void StoryCharacter_StartKind5Animation6Then7(u32 ctx, void *);
void Actor_UpdateKindFiveEntryEight(u32 a, void *);
void StoryCharacter_StartKind5Animation9AndAttach(struct SceneActorManager *ctx, void *,
                                                  u32 a2);
void Actor_UpdateKindFiveEntryTen(u32 a, void *);
void StoryCharacter_UpdateEightWayBurst(u32 context, void *, s32 tick);
void Actor_BeginKindFifteenEntryNine(void *unused, void *);
void Actor_UpdateKindFifteenEntryTenTimed(void *unused, void *, s32 n);
void StoryCharacter_UpdateTwoStageAnimationB(u32 a, void *);
void SceneCharacter_UpdateAnimationFiveSixFive(void *unused, void *);
void SceneCharacter_StartSlowAnimationSeven(void *unused, void *);
void SceneCharacter_StartAnimationSeven(void *unused, void *);
void SceneCharacter_UpdateAnimationSevenSixFive(void *unused, void *);
void SceneCharacter_UpdateAnimationFiveToIdle(u32 a, void *);
void StoryCharacter_UpdateAnimation4State(u32 a, void *);
void StoryCharacter_UpdateAnimation5State(u32 a, void *);
void StoryCharacter_UpdateAnimation6State(u32 a, void *);
void StoryCharacter_UpdateAnimation10State(u32 a, void *);
void StoryCharacter_UpdateTargetApproach(void *unused, void *);
void StoryCharacter_UpdateAnimation11State(u32 a, void *);
void StoryCharacter_UpdateAnimation13State(u32 a, void *);
void StoryCharacter_UpdateDashAnimation13(void *ctx, void *, s32 tick);
void StoryCharacter_UpdateAnimation15State(u32 a, void *);
void StoryCharacter_UpdateAnimation16State(void *context, void *);
void StoryCharacter_UpdateAnimation17State(u32 a, void *);
void StoryCharacter_UpdateAnimation18State(u32 a, void *);
void StoryCharacter_UpdateAnimation20State(u32 a, void *);
void StoryCharacter_RunEntryAnimSequence(u32 a, void *, s32 a2);
void StoryCharacter_UpdateAnimation21State(u32 a, void *, s32 n);
void StoryCharacter_UpdateAnimation22State(u32 a, void *, u32 frame);
void StoryCharacter_StartAnimation23State(u32 a, void *);
void StoryCharacter_UpdateAnimation24State(u32 a, void *);
void StoryCharacter_StartAnimation25State(u32 a, void *);
void StoryCharacter_UpdateAnimation26State(u32 a, void *);
void StoryCharacter_SpawnRaisedEffect(u32 a, void *);
void StoryCharacter_ApproachTargetPose(u32 a, void *);
void StoryCharacter_RunPaletteFlashSequence(u32 a, void *, s32 a2);
void StoryCharacter_StartAndMaybeFinishAnim(u32 a, void *, s32 a2);
void StoryCharacter_StartKind28Animation4(u32 a, void *);
void Actor_UpdateKindTwentyEightEntryFive(u32 a, void *);
void StoryCharacter_RunApproachAndFinishSequence(u32 a, void *, s32 a2);
void StoryCharacter_UpdateDescendingDash(void *ctx, void *, s32 tick);
void StoryCharacter_UpdateHoverBob(u32 context, void *, u32 ticks);
void StoryCharacter_UpdateRiseToTerrain(void *context, void *, s32 tick);
void StoryCharacter_UpdateKind29AttackEffect(u32 a, void *, u32 c);
void StoryCharacter_UpdateParticleDeparture(void *ctx, struct SceneActor *npc, s32 tick);
void StoryCharacter_UpdateFacingAnimation(u32 a, void *, u32 c);
void SceneCharacter_UpdateAnimationThirteen(u32 a, void *);
void SceneCharacter_UpdatePalettePulse(void *context, struct SceneActor *actor);
void SceneCharacter_UpdateAlternatePalettePulse(void *context, struct SceneActor *actor);
void SceneCharacter_UpdateMoveToTarget(void *unused, void *);
void SceneCharacter_UpdateParticleDissolve(void *context, void *, s32 frame);
void SceneCharacter_StartAnimationEleven(void *unused, void *);
void SceneCharacter_UpdateAnimationSeven(u32 a, void *);
void StoryCharacter_UpdateDelayedAttackEffect(u8 *context, void *, s32 frame);
void SceneCharacter_UpdateAnimationTen(u32 a, void *);
void StoryCharacter_StartAnimStep(void *context, void *);
void StoryCharacter_UpdateTargetTurn(struct SceneActorManager *ctx, struct SceneActor *p);
void SceneCharacter_StartAnimationThree(void *context, void *);
void *gSceneCharacterStateEntries[] = {
    NULL,
    Actor_OnHiddenIdleUpdate,
    Actor_OnIdleUpdate,
    Actor_UpdateWalkToPosition,
    Actor_UpdateTurnToAngle,
    Actor_OnDescendingFadeUpdate,
    Actor_OnRisingFadeUpdate,
    Actor_OnConfiguredAnimationUpdate,
    Actor_OnPathFollowUpdate,
    Actor_UpdateTargetFacing,
    Actor_OnTimedIdleUpdate,
    Actor_UpdateNavigationWalk,
    Actor_UpdateNavigationStep,
    SceneActorAnimation_UpdateRouteWalk,
    Actor_UpdateRunToPosition,
    StoryCharacter_SimpleStep,
    SceneCharacter_FaceSceneTarget,
    SceneCharacter_UpdateContinuousBlink,
    SceneCharacter_UpdateSlowingBlink,
    SceneCharacter_UpdateAcceleratingBlink,
    StoryCharacter_StartKind9Or10Animation4,
    StoryCharacter_StartKind9Or10Animation2,
    StoryCharacter_StartKind9Animation6Then5,
    Actor_UpdateKindNineteenEntryFour,
    Actor_UpdateKindNineteenEntrySix,
    Actor_UpdateKindNineteenEntrySeven,
    Actor_UpdateKindTwentyPairEntryFour,
    Actor_UpdateKindFourEntryFour,
    Actor_UpdateKindFourEntryFourFlagsTwo,
    Actor_UpdateKindFourEntryFive,
    Actor_UpdateKindFourEntryFiveFlagsSix,
    Actor_BeginKindFourEntrySix,
    Actor_UpdateKindFourEntrySeven,
    StoryCharacter_UpdateTwoStageAnimation,
    Actor_UpdateKindFourEntryTen,
    Actor_UpdateKindFiveEntryFour,
    Actor_UpdateKindFiveEntryFourFlagsSix,
    Actor_UpdateKindFiveEntryFive,
    StoryCharacter_StartKind5Animation6Then7,
    Actor_UpdateKindFiveEntryEight,
    StoryCharacter_StartKind5Animation9AndAttach,
    Actor_UpdateKindFiveEntryTen,
    StoryCharacter_UpdateEightWayBurst,
    Actor_BeginKindFifteenEntryNine,
    Actor_UpdateKindFifteenEntryTenTimed,
    StoryCharacter_UpdateTwoStageAnimationB,
    SceneCharacter_UpdateAnimationFiveSixFive,
    SceneCharacter_StartSlowAnimationSeven,
    SceneCharacter_StartAnimationSeven,
    SceneCharacter_UpdateAnimationSevenSixFive,
    SceneCharacter_UpdateAnimationFiveToIdle,
    StoryCharacter_UpdateAnimation4State,
    StoryCharacter_UpdateAnimation5State,
    StoryCharacter_UpdateAnimation6State,
    StoryCharacter_UpdateAnimation10State,
    StoryCharacter_UpdateTargetApproach,
    StoryCharacter_UpdateAnimation11State,
    StoryCharacter_UpdateAnimation13State,
    StoryCharacter_UpdateDashAnimation13,
    StoryCharacter_UpdateAnimation15State,
    StoryCharacter_UpdateAnimation16State,
    StoryCharacter_UpdateAnimation17State,
    StoryCharacter_UpdateAnimation18State,
    StoryCharacter_UpdateAnimation20State,
    StoryCharacter_RunEntryAnimSequence,
    StoryCharacter_UpdateAnimation21State,
    StoryCharacter_UpdateAnimation22State,
    StoryCharacter_StartAnimation23State,
    StoryCharacter_UpdateAnimation24State,
    StoryCharacter_StartAnimation25State,
    StoryCharacter_UpdateAnimation26State,
    StoryCharacter_SpawnRaisedEffect,
    StoryCharacter_ApproachTargetPose,
    StoryCharacter_RunPaletteFlashSequence,
    StoryCharacter_StartAndMaybeFinishAnim,
    StoryCharacter_StartKind28Animation4,
    Actor_UpdateKindTwentyEightEntryFive,
    StoryCharacter_RunApproachAndFinishSequence,
    StoryCharacter_UpdateDescendingDash,
    StoryCharacter_UpdateHoverBob,
    StoryCharacter_UpdateRiseToTerrain,
    StoryCharacter_UpdateKind29AttackEffect,
    StoryCharacter_UpdateParticleDeparture,
    StoryCharacter_UpdateFacingAnimation,
    SceneCharacter_UpdateAnimationThirteen,
    SceneCharacter_UpdatePalettePulse,
    SceneCharacter_UpdateAlternatePalettePulse,
    SceneCharacter_UpdateMoveToTarget,
    SceneCharacter_UpdateParticleDissolve,
    SceneCharacter_StartAnimationEleven,
    SceneCharacter_UpdateAnimationSeven,
    StoryCharacter_UpdateDelayedAttackEffect,
    SceneCharacter_UpdateAnimationTen,
    StoryCharacter_StartAnimStep,
    StoryCharacter_UpdateTargetTurn,
    SceneCharacter_StartAnimationThree,
};

s32 SceneCharacter_OnStateChange(struct SceneActor *p)
{
    s32 result;
    if (p->requestedMotion >= 1 && p->requestedMotion <= 0x60) {
        void (*callback)(void) = (void (*)(void))gSceneCharacterStateEntries[p->requestedMotion];
        p->motion = p->requestedMotion;
        p->motionCallback = callback;
        p->stateFrame = 0;
        p->animationEntered = 1;
        p->animationPhase = 0;
        result = 1;
    } else {
        result = 0;
    }
    return result;
}
