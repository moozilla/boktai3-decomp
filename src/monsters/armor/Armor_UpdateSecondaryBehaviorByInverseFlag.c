#include "monsters/armor/scene_combat_actor.h"
void Armor_UpdateAlignedChargeWithDistantStrike(void *);
void Armor_UpdateFacingDecision(void *);
void Armor_UpdateSecondaryBehaviorByInverseFlag(struct SceneCombatActor *actor)
{
    if ((actor->flags & 0x200) == 0)
        Armor_UpdateFacingDecision(actor);
    else
        Armor_UpdateAlignedChargeWithDistantStrike(actor);
}
