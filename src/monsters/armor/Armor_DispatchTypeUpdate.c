#include "global.h"
#include "monsters/armor/scene_combat_actor.h"

struct ArmorSelection;
void Armor_SelectAlignedAttack(struct ArmorSelection *);
struct ArmorDecisionActor;
void Armor_SelectTimedAttack(struct ArmorDecisionActor *);
void Armor_UpdateAxisAttackDecision(struct ArmorDecisionActor *);
void Armor_UpdateAlignedAttackDecision(struct ArmorDecisionActor *);
struct ArmorChaseActor;
void Armor_UpdateMeleeDecision(struct ArmorChaseActor *);
void Armor_UpdateCloseCombatDecision(struct ArmorChaseActor *);
void Armor_UpdateAlignedChargeWithRecovery(void *);
void Armor_UpdateAlignedChargeWithDistantStrike(struct SceneCombatActor *);
void Armor_UpdateTimedAttackMode(void *);
void Armor_UpdateFacingDecision(void *);
void Armor_UpdateAlignedStrikeDecision(struct ArmorDecisionActor *);
void Armor_UpdateModeAttackDecision(struct ArmorDecisionActor *);
void Armor_UpdatePrimaryBehaviorByFlag(struct SceneCombatActor *);
void Armor_UpdateSecondaryBehaviorByFlag(struct SceneCombatActor *);
void Armor_UpdatePrimaryBehaviorByInverseFlag(struct SceneCombatActor *);
void Armor_UpdateSecondaryBehaviorByInverseFlag(struct SceneCombatActor *);
static void *const sArmorTypeUpdateCallbacks[] = {
    Armor_SelectAlignedAttack,
    Armor_SelectTimedAttack,
    Armor_UpdateAxisAttackDecision,
    Armor_UpdateAlignedAttackDecision,
    Armor_UpdateMeleeDecision,
    Armor_UpdateCloseCombatDecision,
    Armor_UpdateAlignedChargeWithRecovery,
    Armor_UpdateAlignedChargeWithDistantStrike,
    Armor_UpdateTimedAttackMode,
    Armor_UpdateFacingDecision,
    Armor_UpdateAlignedStrikeDecision,
    Armor_UpdateModeAttackDecision,
    Armor_UpdatePrimaryBehaviorByFlag,
    Armor_UpdateSecondaryBehaviorByFlag,
    Armor_UpdatePrimaryBehaviorByInverseFlag,
    Armor_UpdateSecondaryBehaviorByInverseFlag,
};

void Armor_DispatchTypeUpdate(struct SceneCombatActor *actor)
{
    if (!(actor->flags & ARMOR_FLAG_DEFEATED))
        Callback_InvokeActor(actor, sArmorTypeUpdateCallbacks[actor->kind]);
}
