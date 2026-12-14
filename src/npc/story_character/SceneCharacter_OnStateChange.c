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
void SceneCharacter_IdleTalkable(void *context, void *);
void SceneCharacter_FaceSceneTarget(void *a, void *b);
void SceneCharacter_UpdateContinuousBlink(void *context, void *);
void SceneCharacter_UpdateSlowingBlink(void *context, void *);
void SceneCharacter_UpdateAcceleratingBlink(void *context, void *, u32 tick);
void Carmilla_StartGesture(u32 ctx, struct SceneActor *p);
void Carmilla_GestureOnce(u32 ctx, void *);
void Carmilla_GestureSequence(u32 ctx, void *);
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
void Trinity_TurnToLook(u32 a, void *);
void Trinity_HoldLook(u32 a, void *);
void Trinity_TalkGesture(u32 a, void *);
void Trinity_DrawWhip(u32 a, void *);
void Trinity_WalkToTarget(void *unused, void *);
void Trinity_CrackWhip(u32 a, void *);
void Trinity_FallOnBackside(u32 a, void *);
void Trinity_KnockedDown(void *ctx, void *, s32 tick);
void Trinity_RecoverFromFall(u32 a, void *);
void Trinity_FallFromSky(void *context, void *);
void Trinity_LandFromFall(u32 a, void *);
void Trinity_ComeTo(u32 a, void *);
void Trinity_StandUp(u32 a, void *);
void Trinity_CrouchBriefly(u32 a, void *, s32 a2);
void Trinity_Crouch(u32 a, void *, s32 n);
void Trinity_Wave(u32 a, void *, u32 frame);
void Trinity_HoldChart(u32 a, void *);
void Trinity_RaiseChart(u32 a, void *);
void Trinity_ShowChart(u32 a, void *);
void Trinity_LowerChart(u32 a, void *);
void Trinity_RaiseSunOrb(u32 a, void *);
void Trinity_DriftUp(u32 a, void *);
void Trinity_AscendInLight(u32 a, void *, s32 a2);
void Trinity_LieFallen(u32 a, void *, s32 a2);
void TrinityBound_StartStruggle(u32 a, void *);
void TrinityBound_StruggleOnce(u32 a, void *);
void TrinityBound_RunSequence(u32 a, void *, s32 a2);
void TrinityBound_DropToGround(void *ctx, void *, s32 tick);
void PhantomSabata_HoverBob(u32 context, void *, u32 ticks);
void PhantomSabata_LandOnTerrain(void *context, void *, s32 tick);
void PhantomSabata_SwingScarf(u32 a, void *, u32 c);
void PhantomSabata_Disperse(void *ctx, struct SceneActor *npc, s32 tick);
void PhantomSabata_FacingGesture(u32 a, void *, u32 c);
void PhantomSabata_HoldFrontPose(u32 a, void *);
void PhantomSabata_PulsePalette(void *context, struct SceneActor *actor);
void PhantomSabata_PulsePaletteAlternate(void *context, struct SceneActor *actor);
void PhantomSabata_MoveToTarget(void *unused, void *);
void PhantomSabata_DissolveIntoOrb(void *context, void *, s32 frame);
void PhantomSabata_StandFront(void *unused, void *);
void PhantomSabata_TurnAside(u32 a, void *);
void PhantomSabata_SwingScarfDelayed(u8 *context, void *, s32 frame);
void PhantomSabata_Spin(u32 a, void *);
void SceneCharacter_IdleTalkablePose(void *context, void *);
void SceneCharacter_IdleFaceTarget(struct SceneActorManager *ctx, struct SceneActor *p);
void SceneCharacter_StartWalkAnimation(void *context, void *);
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
    SceneCharacter_IdleTalkable,
    SceneCharacter_FaceSceneTarget,
    SceneCharacter_UpdateContinuousBlink,
    SceneCharacter_UpdateSlowingBlink,
    SceneCharacter_UpdateAcceleratingBlink,
    Carmilla_StartGesture,
    Carmilla_GestureOnce,
    Carmilla_GestureSequence,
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
    Trinity_TurnToLook,
    Trinity_HoldLook,
    Trinity_TalkGesture,
    Trinity_DrawWhip,
    Trinity_WalkToTarget,
    Trinity_CrackWhip,
    Trinity_FallOnBackside,
    Trinity_KnockedDown,
    Trinity_RecoverFromFall,
    Trinity_FallFromSky,
    Trinity_LandFromFall,
    Trinity_ComeTo,
    Trinity_StandUp,
    Trinity_CrouchBriefly,
    Trinity_Crouch,
    Trinity_Wave,
    Trinity_HoldChart,
    Trinity_RaiseChart,
    Trinity_ShowChart,
    Trinity_LowerChart,
    Trinity_RaiseSunOrb,
    Trinity_DriftUp,
    Trinity_AscendInLight,
    Trinity_LieFallen,
    TrinityBound_StartStruggle,
    TrinityBound_StruggleOnce,
    TrinityBound_RunSequence,
    TrinityBound_DropToGround,
    PhantomSabata_HoverBob,
    PhantomSabata_LandOnTerrain,
    PhantomSabata_SwingScarf,
    PhantomSabata_Disperse,
    PhantomSabata_FacingGesture,
    PhantomSabata_HoldFrontPose,
    PhantomSabata_PulsePalette,
    PhantomSabata_PulsePaletteAlternate,
    PhantomSabata_MoveToTarget,
    PhantomSabata_DissolveIntoOrb,
    PhantomSabata_StandFront,
    PhantomSabata_TurnAside,
    PhantomSabata_SwingScarfDelayed,
    PhantomSabata_Spin,
    SceneCharacter_IdleTalkablePose,
    SceneCharacter_IdleFaceTarget,
    SceneCharacter_StartWalkAnimation,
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
