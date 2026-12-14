#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "bosses/vanargand/vanargand_stage_colors.h"
void Sound_PlaySong(u32);
void CpuSet(const void *, void *, u32);

// confidence=low: consumes byte AA and installs its callback from the mode table.
void Vanargand_Idle(void *, s32);
void Vanargand_RegrowHalf(struct VanargandPairAttack *);
void Vanargand_UpdateChargeBeam(struct VanargandPairAttack *);
void Vanargand_UpdateVolley(struct VanargandPairAttack *);
void Vanargand_UpdateSideStrike(struct VanargandPairAttack *);
void Vanargand_UpdateAlternateSlam(struct VanargandPairAttack *);
void Vanargand_UpdateDoubleImpact(struct VanargandPairAttack *);
void Vanargand_UpdateStrikeFlurry(struct VanargandPairAttack *);
void Vanargand_UpdateGrabAndCarry(struct VanargandPairAttack *);
void Vanargand_UpdatePincer(struct VanargandPairAttack *);
void Vanargand_UpdateRepeatedPincer(struct VanargandPairAttack *);
void Vanargand_UpdateShockwave(struct VanargandPairAttack *);
void Vanargand_UpdateDescend(struct VanargandPairAttack *);
void Vanargand_UpdateReturnMid(struct VanargandPairAttack *);
void Vanargand_UpdateLongHold(struct VanargandPairAttack *);
void Vanargand_UpdateRise(struct VanargandPairAttack *);
void Vanargand_UpdateDrain(struct VanargandPairAttack *);
void Vanargand_UpdateReleasePlayer(struct VanargandPairAttack *);
void Vanargand_UpdateDash(struct VanargandPairAttack *);
void Vanargand_UpdateHitLeap(void *, s32);
void Vanargand_UpdateDefeat(struct VanargandPairAttack *);
void Vanargand_UpdateStaggerLeap(struct VanargandPairAttack *);
void Vanargand_UpdateRecover(struct VanargandPairAttack *, s32);
void Vanargand_UpdateBitten(void *, s32);
void Vanargand_UpdateKnockback(void *, s32);
void Vanargand_HoldScriptPoseA(void *, s32);
void Vanargand_HoldScriptPoseB(struct VanargandPairAttack *);
void Vanargand_HoldScriptRoar(struct VanargandPairAttack *);
void Vanargand_HoldScriptPoseC(void *, s32);
void Vanargand_WaitForPlayerFree(struct VanargandPairAttack *);
void Vanargand_UpdatePartReveal(struct VanargandPairAttack *);
static void *sVanargandMoveHandlers[] = {
    NULL,
    Vanargand_Idle,
    Vanargand_RegrowHalf,
    Vanargand_UpdateChargeBeam,
    Vanargand_UpdateVolley,
    Vanargand_UpdateSideStrike,
    Vanargand_UpdateAlternateSlam,
    Vanargand_UpdateDoubleImpact,
    Vanargand_UpdateStrikeFlurry,
    Vanargand_UpdateGrabAndCarry,
    Vanargand_UpdatePincer,
    Vanargand_UpdateRepeatedPincer,
    Vanargand_UpdateShockwave,
    Vanargand_UpdateDescend,
    Vanargand_UpdateReturnMid,
    Vanargand_UpdateLongHold,
    Vanargand_UpdateRise,
    Vanargand_UpdateDrain,
    Vanargand_UpdateReleasePlayer,
    Vanargand_UpdateDash,
    Vanargand_UpdateHitLeap,
    Vanargand_UpdateDefeat,
    Vanargand_UpdateStaggerLeap,
    Vanargand_UpdateRecover,
    Vanargand_UpdateBitten,
    Vanargand_UpdateKnockback,
    Vanargand_HoldScriptPoseA,
    Vanargand_HoldScriptPoseB,
    Vanargand_HoldScriptRoar,
    Vanargand_HoldScriptPoseC,
    Vanargand_WaitForPlayerFree,
    Vanargand_UpdatePartReveal,
};
void Vanargand_SetPairedMotionParameter(void *, u16);
s32 Vanargand_StartRequestedMove(struct VanargandPairAttack *p)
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
    callback = sVanargandMoveHandlers[p->base.actionAnimation];
    Vanargand_EnterMove(p, p->base.actionAnimation, callback);
    return 1;
}
