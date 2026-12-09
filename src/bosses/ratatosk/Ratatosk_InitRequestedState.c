#include "global.h"
#include "bosses/ratatosk/ratatosk.h"

void Ratatosk_UpdateDirectionalAnimation(struct Ratatosk *, s32);
void Ratatosk_UpdateEightDirectionAnimation(struct Ratatosk *, s32);
void SceneActorAnimation_UpdateSwoopMotion(struct Ratatosk *, s32);
void SceneActorAnimation_UpdateSwoopApproach(struct Ratatosk *, int);
void SceneActorAnimation_UpdateDiveApproach(struct Ratatosk *, int);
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
void SceneActor_BeginTimedAnimation(struct Ratatosk *, s32);
void Ratatosk_UpdateReactionAnimation(struct Ratatosk *, s32);
void SceneActor_UpdateAnimation33Timer(struct Ratatosk *, s32);
void SceneActor_UpdateAnimation7Timer(struct Ratatosk *, s32);
void SceneActor_BeginConditionalAnimation8(struct Ratatosk *);
void SceneActor_UpdateAnimation15Cycle(struct Ratatosk *, s32);
void SceneActor_UpdateAnimation0Timer(struct Ratatosk *, s32);
void Ratatosk_UpdateDecayingShake(struct Ratatosk *, int);
void SceneActors_UpdateSpawnShake(struct Ratatosk *, int);
void SceneActors_UpdateTimedDirectionalAnimation(struct Ratatosk *, int);
void SceneActors_UpdateTimedAnimationReset(struct Ratatosk *, int);
void SceneActor_UpdateAnimationDTimer(struct Ratatosk *, s32);
void SceneActors_UpdateOrbitingParticleAnimation(struct Ratatosk *);
void Ratatosk_UpdateTurnToSavedAngle(struct Ratatosk *);
static void (*sRatatoskReactionHandlers[])() = {
    NULL,
    Ratatosk_UpdateDirectionalAnimation,
    Ratatosk_UpdateEightDirectionAnimation,
    SceneActorAnimation_UpdateSwoopMotion,
    SceneActorAnimation_UpdateSwoopApproach,
    SceneActorAnimation_UpdateDiveApproach,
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
    SceneActor_BeginTimedAnimation,
    Ratatosk_UpdateReactionAnimation,
    SceneActor_UpdateAnimation33Timer,
    SceneActor_UpdateAnimation7Timer,
    SceneActor_BeginConditionalAnimation8,
    SceneActor_UpdateAnimation15Cycle,
    SceneActor_UpdateAnimation0Timer,
    Ratatosk_UpdateDecayingShake,
    SceneActors_UpdateSpawnShake,
    SceneActors_UpdateTimedDirectionalAnimation,
    SceneActors_UpdateTimedAnimationReset,
    SceneActor_UpdateAnimationDTimer,
    SceneActors_UpdateOrbitingParticleAnimation,
    Ratatosk_UpdateTurnToSavedAngle,
};

u32 Ratatosk_InitRequestedState(struct Ratatosk *p)
{
    if ((u8)(p->actionAnimation - 1) > 0x24)
        return FALSE;
    Ratatosk_StartReaction(p, sRatatoskReactionHandlers[p->actionAnimation], p->actionAnimation);
    return TRUE;
}
