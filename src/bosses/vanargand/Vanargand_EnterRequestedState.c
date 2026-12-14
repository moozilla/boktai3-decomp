#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "bosses/vanargand/vanargand_stage_colors.h"
void Sound_PlaySong(u32);
void CpuSet(const void *, void *, u32);

// confidence=low: consumes byte AA and installs its callback from the mode table.
void Vanargand_Idle(void *, s32);
void Vanargand_RegrowHalf(struct VanargandPairAttack *);
void Vanargand_UpdateChargeSequence(struct VanargandPairAttack *);
void Vanargand_UpdateSweepingProjectileAttack(struct VanargandPairAttack *);
void Vanargand_UpdateSideStrike(struct VanargandPairAttack *);
void Vanargand_UpdateAlternatingPairAttack(struct VanargandPairAttack *);
void Vanargand_UpdateDoubleImpact(struct VanargandPairAttack *);
void Vanargand_UpdateStrikeFlurry(struct VanargandPairAttack *);
void Vanargand_UpdateGrabAndCarry(struct VanargandPairAttack *);
void Vanargand_UpdatePincer(struct VanargandPairAttack *);
void Vanargand_UpdateRepeatedPincer(struct VanargandPairAttack *);
void Vanargand_UpdateShockwave(struct VanargandPairAttack *);
void Vanargand_UpdateDescendTrack(struct VanargandPairAttack *);
void Vanargand_UpdateMotionReturn(struct VanargandPairAttack *);
void Vanargand_UpdateLongHold(struct VanargandPairAttack *);
void Vanargand_UpdateRise(struct VanargandPairAttack *);
void Vanargand_UpdatePlayerDrain(struct VanargandPairAttack *);
void Vanargand_UpdateCaptureRelease(struct VanargandPairAttack *);
void Vanargand_UpdateTargetDash(struct VanargandPairAttack *);
void Vanargand_UpdateHitLeap(void *, s32);
void Vanargand_RunDefeatSequence(struct VanargandPairAttack *);
void Vanargand_UpdateStaggerLeap(struct VanargandPairAttack *);
void Vanargand_UpdateRecover(struct VanargandPairAttack *, s32);
void Vanargand_UpdateFlinch(void *, s32);
void Vanargand_UpdateKnockback(void *, s32);
void Vanargand_HoldScriptPoseA(void *, s32);
void Vanargand_HoldScriptPoseB(struct VanargandPairAttack *);
void Vanargand_HoldScriptRoar(struct VanargandPairAttack *);
void Vanargand_HoldScriptPoseC(void *, s32);
void Vanargand_WaitForPlayerFree(struct VanargandPairAttack *);
void Vanargand_UpdatePartReveal(struct VanargandPairAttack *);
static void *sVanargandStateHandlers[] = {
    NULL,
    Vanargand_Idle,
    Vanargand_RegrowHalf,
    Vanargand_UpdateChargeSequence,
    Vanargand_UpdateSweepingProjectileAttack,
    Vanargand_UpdateSideStrike,
    Vanargand_UpdateAlternatingPairAttack,
    Vanargand_UpdateDoubleImpact,
    Vanargand_UpdateStrikeFlurry,
    Vanargand_UpdateGrabAndCarry,
    Vanargand_UpdatePincer,
    Vanargand_UpdateRepeatedPincer,
    Vanargand_UpdateShockwave,
    Vanargand_UpdateDescendTrack,
    Vanargand_UpdateMotionReturn,
    Vanargand_UpdateLongHold,
    Vanargand_UpdateRise,
    Vanargand_UpdatePlayerDrain,
    Vanargand_UpdateCaptureRelease,
    Vanargand_UpdateTargetDash,
    Vanargand_UpdateHitLeap,
    Vanargand_RunDefeatSequence,
    Vanargand_UpdateStaggerLeap,
    Vanargand_UpdateRecover,
    Vanargand_UpdateFlinch,
    Vanargand_UpdateKnockback,
    Vanargand_HoldScriptPoseA,
    Vanargand_HoldScriptPoseB,
    Vanargand_HoldScriptRoar,
    Vanargand_HoldScriptPoseC,
    Vanargand_WaitForPlayerFree,
    Vanargand_UpdatePartReveal,
};
void Vanargand_SetPairedMotionParameter(void *, u16);
s32 Vanargand_EnterRequestedState(struct VanargandPairAttack *p)
{
    void *callback;
    if (p->base.actionAnimation == 0 || p->base.actionAnimation > 32)
        return 0;
    {
        u32 a = 2, b = 4;
        p->bobFrequency = a;
        p->bobShift = b;
    }
    Vanargand_SetPairedMotionParameter(p->pair, p->bodyAttack);
    callback = sVanargandStateHandlers[p->base.actionAnimation];
    Vanargand_EnterState(p, p->base.actionAnimation, callback);
    return 1;
}
