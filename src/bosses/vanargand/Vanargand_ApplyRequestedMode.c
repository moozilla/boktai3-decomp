#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "bosses/vanargand/vanargand_stage_colors.h"
void Sound_PlaySong(u32);
void CpuSet(const void *, void *, u32);

// confidence=low: consumes byte AA and installs its callback from the mode table.
void ActorSoundPhase_StartFlaggedAnimation(void *, s32);
void Vanargand_UpdateSingleHalfAction(struct VanargandPairAttack *);
void Vanargand_UpdateChargeSequence(struct VanargandPairAttack *);
void Vanargand_UpdateSweepingProjectileAttack(struct VanargandPairAttack *);
void Vanargand_UpdateFacingPairAttack(struct VanargandPairAttack *);
void Vanargand_UpdateAlternatingPairAttack(struct VanargandPairAttack *);
void Vanargand_UpdateChargedPairAttack(struct VanargandPairAttack *);
void Vanargand_UpdateRepeatedPairAttack(struct VanargandPairAttack *);
void Vanargand_UpdateMovingPairAttack(struct VanargandPairAttack *);
void Vanargand_UpdateSequencedPairAttack(struct VanargandPairAttack *);
void Vanargand_UpdateSynchronizedPairAttack(struct VanargandPairAttack *);
void Vanargand_UpdatePairedAttack(struct VanargandPairAttack *);
void Vanargand_UpdateDescendTrack(struct VanargandPairAttack *);
void Vanargand_UpdateMotionReturn(struct VanargandPairAttack *);
void Vanargand_UpdateTimedAnimationAttack(struct VanargandPairAttack *);
void Vanargand_UpdateMotionTrack(struct VanargandPairAttack *);
void Vanargand_UpdatePlayerDrain(struct VanargandPairAttack *);
void Vanargand_UpdateCaptureSetup(struct VanargandPairAttack *);
void Vanargand_UpdateTargetDash(struct VanargandPairAttack *);
void Vanargand_UpdatePaletteLeap(void *, s32);
void Vanargand_RunDefeatSequence(struct VanargandPairAttack *);
void Vanargand_UpdateLeapTrack(struct VanargandPairAttack *);
void Vanargand_UpdateAnimationGate(struct VanargandPairAttack *, s32);
void ActorSoundPhase_StartTimedAnimation(void *, s32);
void Vanargand_UpdateOffsetMotion(void *, s32);
void Vanargand_OnPrimaryStopState(void *, s32);
void ActorSoundPhase_StartAnimation15(struct VanargandPairAttack *);
void ActorSoundPhase_StartAnimation4(struct VanargandPairAttack *);
void Vanargand_OnAlternateStopState(void *, s32);
void Vanargand_WaitForActionRelease(struct VanargandPairAttack *);
void Vanargand_UpdateDelayedPartAnimation(struct VanargandPairAttack *);
static void *sVanargandRequestedModeHandlers[] = {
    NULL,
    ActorSoundPhase_StartFlaggedAnimation,
    Vanargand_UpdateSingleHalfAction,
    Vanargand_UpdateChargeSequence,
    Vanargand_UpdateSweepingProjectileAttack,
    Vanargand_UpdateFacingPairAttack,
    Vanargand_UpdateAlternatingPairAttack,
    Vanargand_UpdateChargedPairAttack,
    Vanargand_UpdateRepeatedPairAttack,
    Vanargand_UpdateMovingPairAttack,
    Vanargand_UpdateSequencedPairAttack,
    Vanargand_UpdateSynchronizedPairAttack,
    Vanargand_UpdatePairedAttack,
    Vanargand_UpdateDescendTrack,
    Vanargand_UpdateMotionReturn,
    Vanargand_UpdateTimedAnimationAttack,
    Vanargand_UpdateMotionTrack,
    Vanargand_UpdatePlayerDrain,
    Vanargand_UpdateCaptureSetup,
    Vanargand_UpdateTargetDash,
    Vanargand_UpdatePaletteLeap,
    Vanargand_RunDefeatSequence,
    Vanargand_UpdateLeapTrack,
    Vanargand_UpdateAnimationGate,
    ActorSoundPhase_StartTimedAnimation,
    Vanargand_UpdateOffsetMotion,
    Vanargand_OnPrimaryStopState,
    ActorSoundPhase_StartAnimation15,
    ActorSoundPhase_StartAnimation4,
    Vanargand_OnAlternateStopState,
    Vanargand_WaitForActionRelease,
    Vanargand_UpdateDelayedPartAnimation,
};
void Vanargand_SetPairedMotionParameter(void *, u16);
s32 Vanargand_ApplyRequestedMode(struct VanargandPairAttack *p)
{
    void *callback;
    if (p->requestedAnimation == 0 || p->requestedAnimation > 32)
        return 0;
    {
        u32 a = 2, b = 4;
        p->attackParameter5B8 = a;
        p->attackParameter5BA = b;
    }
    Vanargand_SetPairedMotionParameter(p->pair, p->parameter584);
    callback = sVanargandRequestedModeHandlers[p->requestedAnimation];
    Vanargand_StartReaction(p, p->requestedAnimation, callback);
    return 1;
}
