#include "monsters/armor/scene_combat_actor.h"
void Armor_UpdateAlignedChargeWithDistantStrike(void *);
void Armor_UpdateFacingDecision(void *);
void Armor_UpdateSecondaryBehaviorByFlag(struct SceneCombatActor *actor)
{
    if ((actor->flags & ARMOR_FLAG_SECOND_FORM) == 0)
        Armor_UpdateAlignedChargeWithDistantStrike(actor);
    else
        Armor_UpdateFacingDecision(actor);
}
