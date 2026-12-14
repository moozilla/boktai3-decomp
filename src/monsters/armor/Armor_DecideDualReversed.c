#include "monsters/armor/scene_combat_actor.h"
void Armor_DecideFlame(void *);
void Armor_DecideFrost(void *);
void Armor_DecideDualReversed(struct SceneCombatActor *actor)
{
    if ((actor->flags & ARMOR_FLAG_SECOND_FORM) == 0)
        Armor_DecideFrost(actor);
    else
        Armor_DecideFlame(actor);
}
