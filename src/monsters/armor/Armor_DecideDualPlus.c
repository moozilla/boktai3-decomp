#include "monsters/armor/scene_combat_actor.h"
void Armor_DecideFlamePlus(void *);
void Armor_DecideFrostPlus(void *);
void Armor_DecideDualPlus(struct SceneCombatActor *actor)
{
    if ((actor->flags & ARMOR_FLAG_SECOND_FORM) == 0)
        Armor_DecideFlamePlus(actor);
    else
        Armor_DecideFrostPlus(actor);
}
