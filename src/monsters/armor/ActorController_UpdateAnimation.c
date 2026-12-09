#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "monsters/armor/scene_combat_actor.h"
#include "engine/video/anim_sprite.h"
#include "engine/engine_pause.h"
#include "player/player_slot_status.h"

void Armor_EnterFacingAnimation(struct SceneCombatActor *);
void Armor_UpdateWalkNormal(u32);
void Armor_UpdatePositiveTurnNormal(u8 *);
void Armor_UpdateNegativeTurnNormal(u8 *);
void ActorController_UpdateResetMotion(struct SceneCombatActor *);
void ActorController_UpdateFastMotionReset(struct SceneCombatActor *);
void ActorController_UpdateAttackCollider(struct SceneCombatActor *);
void ActorController_UpdateHeavyAttackCollider(struct SceneCombatActor *);
void ActorController_UpdateFixedAnimationTransition(struct SceneCombatActor *);
void ActorController_UpdateMovingAttackCollider(struct SceneCombatActor *);
void ActorController_UpdateFadeAnimationTransition(struct SceneCombatActor *);
void ActorController_UpdateSoundedAnimationTransition(struct SceneCombatActor *);
void ActorController_UpdatePaletteAnimationTransition(struct SceneCombatActor *);
void ActorController_UpdateLayeredMid(struct SceneCombatActor *);
void ActorController_UpdateLayeredEnd(struct SceneCombatActor *);
void ActorController_UpdateLayeredMidNoSound(struct SceneCombatActor *);
void ActorController_UpdateLayeredMidWithRestoreDelay(struct SceneCombatActor *);
void ActorController_UpdateBounceParticle(struct SceneCombatActor *);
void Armor_UpdateDefeatSequence(struct SceneCombatActor *);
void Armor_UpdateWalkHeavy(u32);
void Armor_UpdatePositiveTurnSlow(s32);
void ActorController_UpdateNegativeTurnSpeed91(struct SceneCombatActor *);
void Armor_UpdateWalkFast(u32);
void Armor_UpdatePositiveTurnFast(s32);
void Armor_UpdateNegativeTurnFast(s32);
struct ArmorWalkController;
void Armor_UpdateRun(struct ArmorWalkController *);
void ActorController_UpdatePositiveTurnSpeed32(struct SceneCombatActor *);
void ActorController_UpdateNegativeTurnSpeed32(struct SceneCombatActor *);
void ArmorActor_UpdateFixedSpeedMotion(struct SceneCombatActor *);
void ActorController_UpdateMovementVelocity(struct SceneCombatActor *);
void ActorController_UpdateChargeAttackTransition(struct SceneCombatActor *);
void Armor_UpdateWalkNormalWithScatterEffect(struct ArmorWalkController *);
void Armor_UpdateRunWithScatterEffect(struct ArmorWalkController *);
void ActorController_FinishDelayedTransition(struct SceneCombatActor *);
void Armor_UpdateStrafeNormal(struct ArmorWalkController *);
void Armor_UpdateStrafeNormalWithScatterEffect(struct ArmorWalkController *);
void ActorController_UpdateRetreatMotion(struct SceneCombatActor *);
void Armor_UpdateStrafeFast(struct ArmorWalkController *);
void Armor_UpdateWalkFaster(u32);
void Armor_UpdatePositiveTurnFaster(s32);
void Armor_UpdateNegativeTurnFaster(s32);
void Armor_UpdateStrafeFaster(struct ArmorWalkController *);
void ActorController_UpdateTimedMotion(struct SceneCombatActor *);
void ActorController_UpdateDecayingVelocity(struct SceneCombatActor *);
void Armor_UpdateWalkFastWithTrailEffect(struct ArmorWalkController *);
void Armor_UpdateRunWithTrailEffect(struct ArmorWalkController *);
void ActorController_UpdateBreakApartTransition(struct SceneCombatActor *);
void ActorController_CompleteMotionTransition(struct SceneCombatActor *);
void ActorController_UpdateArmorAnimationTransition(struct SceneCombatActor *);
void ActorController_UpdateLayeredAnimationTransition(struct SceneCombatActor *);
void DirectionalActor_UpdateSequence(struct SceneCombatActor *);
static void *const sActorControllerActionCallbacks[] = {
    Armor_EnterFacingAnimation,
    Armor_UpdateWalkNormal,
    Armor_UpdatePositiveTurnNormal,
    Armor_UpdateNegativeTurnNormal,
    ActorController_UpdateResetMotion,
    ActorController_UpdateFastMotionReset,
    ActorController_UpdateAttackCollider,
    ActorController_UpdateHeavyAttackCollider,
    ActorController_UpdateFixedAnimationTransition,
    ActorController_UpdateMovingAttackCollider,
    ActorController_UpdateFadeAnimationTransition,
    ActorController_UpdateSoundedAnimationTransition,
    ActorController_UpdatePaletteAnimationTransition,
    ActorController_UpdateLayeredMid,
    ActorController_UpdateLayeredEnd,
    ActorController_UpdateLayeredMidNoSound,
    ActorController_UpdateLayeredMidWithRestoreDelay,
    ActorController_UpdateBounceParticle,
    Armor_UpdateDefeatSequence,
    Armor_UpdateWalkHeavy,
    Armor_UpdatePositiveTurnSlow,
    ActorController_UpdateNegativeTurnSpeed91,
    Armor_UpdateWalkFast,
    Armor_UpdatePositiveTurnFast,
    Armor_UpdateNegativeTurnFast,
    Armor_UpdateRun,
    ActorController_UpdatePositiveTurnSpeed32,
    ActorController_UpdateNegativeTurnSpeed32,
    ArmorActor_UpdateFixedSpeedMotion,
    ActorController_UpdateMovementVelocity,
    ActorController_UpdateChargeAttackTransition,
    Armor_UpdateWalkNormalWithScatterEffect,
    Armor_UpdateRunWithScatterEffect,
    ActorController_FinishDelayedTransition,
    Armor_UpdateStrafeNormal,
    Armor_UpdateStrafeNormalWithScatterEffect,
    ActorController_UpdateRetreatMotion,
    Armor_UpdateStrafeFast,
    Armor_UpdateWalkFaster,
    Armor_UpdatePositiveTurnFaster,
    Armor_UpdateNegativeTurnFaster,
    Armor_UpdateStrafeFaster,
    ActorController_UpdateTimedMotion,
    ActorController_UpdateDecayingVelocity,
    Armor_UpdateWalkFastWithTrailEffect,
    Armor_UpdateRunWithTrailEffect,
    ActorController_UpdateBreakApartTransition,
    ActorController_CompleteMotionTransition,
    ActorController_UpdateArmorAnimationTransition,
    ActorController_UpdateLayeredAnimationTransition,
    DirectionalActor_UpdateSequence,
};

void ActorController_UpdateAnimation(struct SceneCombatActor *p)
{
    struct AnimSprite *anim;
    if (!Engine_PauseBits(0x400)) {
        u32 four = 4;
        if (!(gPlayerSlotStatus[0] & four))
            Callback_InvokeActor(p, sActorControllerActionCallbacks[p->action]);
    }
    p->animationComplete = 0;
    anim = (void *)((u8 *)p + 0xB4);
    if (Anim_Step(anim, (u8 *)p + 0x94))
        p->animationComplete = 1;
    if (p->animationStatus & 1)
        p->animationComplete = 1;
    if (p->flags & 0x800)
        anim->flags |= 1;
    else
        anim->flags &= ~1;
    if (p->flags & 0x400)
        anim->flags |= 0x200;
    else
        anim->flags &= ~0x200;
    p->actionCounter++;
}
