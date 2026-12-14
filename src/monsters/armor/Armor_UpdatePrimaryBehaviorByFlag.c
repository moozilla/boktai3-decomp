#include "monsters/armor/scene_combat_actor.h"
void Armor_UpdateAlignedChargeWithRecovery(void *);
void Armor_UpdateTimedAttackMode(void *);
void Armor_UpdatePrimaryBehaviorByFlag(struct SceneCombatActor *actor)
{
    if ((actor->flags & ARMOR_FLAG_SECOND_FORM) == 0)
        Armor_UpdateAlignedChargeWithRecovery(actor);
    else
        Armor_UpdateTimedAttackMode(actor);
}
