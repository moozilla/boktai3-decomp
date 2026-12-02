#include "monsters/armor/scene_combat_actor.h"
void Armor_UpdateAlignedChargeWithRecovery(void *);
void Armor_UpdateTimedAttackMode(void *);
void Armor_UpdatePrimaryBehaviorByInverseFlag(struct SceneCombatActor *actor)
{
    if ((actor->flags & 0x200) == 0)
        Armor_UpdateTimedAttackMode(actor);
    else
        Armor_UpdateAlignedChargeWithRecovery(actor);
}
