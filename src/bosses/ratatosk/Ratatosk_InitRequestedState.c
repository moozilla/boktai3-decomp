#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateDirectionalAnimation(struct Ratatosk *, s32);
void Ratatosk_UpdateEightDirectionAnimation(struct Ratatosk *, s32);
void Ratatosk_MoveStretch(struct Ratatosk *, s32);
void Ratatosk_MoveDash(struct Ratatosk *, int);
void Ratatosk_MoveDashFourWay(struct Ratatosk *, int);
void Ratatosk_UpdateRadialSummonAttack(struct Ratatosk *, s32);
void Ratatosk_UpdateTimedAttack(struct Ratatosk *, s32);
void ActorMotion_UpdateTimedPaletteAnimation(struct Ratatosk *, s32);
void Ratatosk_UpdateProjectileVolley(struct Ratatosk *, s32);
void Ratatosk_UpdateHomingShot(struct Ratatosk *, s32);
void Ratatosk_UpdateSunOrbSummon(struct Ratatosk *, s32);
void Ratatosk_UpdatePointEffectAnimation(struct Ratatosk *, s32);
void Ratatosk_UpdateShrinkingAnimation(struct Ratatosk *, s32);
void Ratatosk_UpdateFadeIn(struct Ratatosk *, s32);
void Ratatosk_UpdateDefeatSequence(struct Ratatosk *, s32);
void Ratatosk_BeginDirectionalReaction(void);
void Ratatosk_UpdateDirectionalRecovery(void);
void Ratatosk_UpdateKnockbackRecovery(struct Ratatosk *, s32);
void Ratatosk_UpdateOrbitingParticlePose(struct Ratatosk *);
void Ratatosk_UpdateLongTimedPose(struct Ratatosk *, s32);
void Ratatosk_UpdateTimedPose(struct Ratatosk *, s32);
void Ratatosk_UpdateTimedPoseVariant(struct Ratatosk *, s32);
void Ratatosk_MoveStandTranslucent(struct Ratatosk *, s32);
void Ratatosk_UpdateReactionAnimation(struct Ratatosk *, s32);
void Ratatosk_MoveGestureShort(struct Ratatosk *, s32);
void Ratatosk_MoveLash(struct Ratatosk *, s32);
void Ratatosk_MoveRaiseRing(struct Ratatosk *);
void Ratatosk_MoveTwirl(struct Ratatosk *, s32);
void Ratatosk_MoveStand(struct Ratatosk *, s32);
void Ratatosk_UpdateDecayingShake(struct Ratatosk *, int);
void Ratatosk_MoveShake(struct Ratatosk *, int);
void Ratatosk_MoveChakramPose(struct Ratatosk *, int);
void Ratatosk_MoveHurtPose(struct Ratatosk *, int);
void Ratatosk_MoveChakramPoseShort(struct Ratatosk *, s32);
void Ratatosk_MoveWhipSpinCutscene(struct Ratatosk *);
void Ratatosk_UpdateTurnToSavedAngle(struct Ratatosk *);
static void (*sRatatoskReactionHandlers[])() = {
    NULL,
    Ratatosk_UpdateDirectionalAnimation,
    Ratatosk_UpdateEightDirectionAnimation,
    Ratatosk_MoveStretch,
    Ratatosk_MoveDash,
    Ratatosk_MoveDashFourWay,
    Ratatosk_UpdateRadialSummonAttack,
    Ratatosk_UpdateTimedAttack,
    ActorMotion_UpdateTimedPaletteAnimation,
    Ratatosk_UpdateProjectileVolley,
    Ratatosk_UpdateHomingShot,
    Ratatosk_UpdateSunOrbSummon,
    Ratatosk_UpdatePointEffectAnimation,
    Ratatosk_UpdateShrinkingAnimation,
    Ratatosk_UpdateFadeIn,
    Ratatosk_UpdateDefeatSequence,
    Ratatosk_BeginDirectionalReaction,
    Ratatosk_UpdateDirectionalRecovery,
    Ratatosk_UpdateKnockbackRecovery,
    Ratatosk_UpdateOrbitingParticlePose,
    Ratatosk_UpdateLongTimedPose,
    Ratatosk_UpdateTimedPose,
    Ratatosk_UpdateTimedPoseVariant,
    Ratatosk_MoveStandTranslucent,
    Ratatosk_UpdateReactionAnimation,
    Ratatosk_MoveGestureShort,
    Ratatosk_MoveLash,
    Ratatosk_MoveRaiseRing,
    Ratatosk_MoveTwirl,
    Ratatosk_MoveStand,
    Ratatosk_UpdateDecayingShake,
    Ratatosk_MoveShake,
    Ratatosk_MoveChakramPose,
    Ratatosk_MoveHurtPose,
    Ratatosk_MoveChakramPoseShort,
    Ratatosk_MoveWhipSpinCutscene,
    Ratatosk_UpdateTurnToSavedAngle,
};

u32 Ratatosk_InitRequestedState(struct Ratatosk *p)
{
    if ((u8)(p->actionAnimation - 1) > 0x24)
        return FALSE;
    Ratatosk_StartReaction(p, sRatatoskReactionHandlers[p->actionAnimation], p->actionAnimation);
    return TRUE;
}
