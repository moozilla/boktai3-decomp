#include "global.h"
#include "monsters/armor/scene_combat_actor.h"

struct ArmorSelection;
void Armor_DecideBronze(struct ArmorSelection *);
struct ArmorDecisionActor;
void Armor_DecideIron(struct ArmorDecisionActor *);
void Armor_DecideEarth(struct ArmorDecisionActor *);
void Armor_DecideEarthPlus(struct ArmorDecisionActor *);
struct ArmorChaseActor;
void Armor_DecideCloud(struct ArmorChaseActor *);
void Armor_DecideCloudPlus(struct ArmorChaseActor *);
void Armor_DecideFlame(void *);
void Armor_DecideFlamePlus(struct SceneCombatActor *);
void Armor_DecideFrost(void *);
void Armor_DecideFrostPlus(void *);
void Armor_DecideBlackKnightUnused(struct ArmorDecisionActor *);
void Armor_DecideBlackKnight(struct ArmorDecisionActor *);
void Armor_DecideDual(struct SceneCombatActor *);
void Armor_DecideDualPlus(struct SceneCombatActor *);
void Armor_DecideDualReversed(struct SceneCombatActor *);
void Armor_DecideDualPlusReversed(struct SceneCombatActor *);
static void *const sArmorTypeUpdateCallbacks[] = {
    Armor_DecideBronze,
    Armor_DecideIron,
    Armor_DecideEarth,
    Armor_DecideEarthPlus,
    Armor_DecideCloud,
    Armor_DecideCloudPlus,
    Armor_DecideFlame,
    Armor_DecideFlamePlus,
    Armor_DecideFrost,
    Armor_DecideFrostPlus,
    Armor_DecideBlackKnightUnused,
    Armor_DecideBlackKnight,
    Armor_DecideDual,
    Armor_DecideDualPlus,
    Armor_DecideDualReversed,
    Armor_DecideDualPlusReversed,
};

void Armor_DispatchTypeUpdate(struct SceneCombatActor *actor)
{
    if (!(actor->flags & ARMOR_FLAG_DEFEATED))
        Callback_InvokeActor(actor, sArmorTypeUpdateCallbacks[actor->kind]);
}
