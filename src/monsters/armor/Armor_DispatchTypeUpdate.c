#include "global.h"
#include "monsters/armor/scene_combat_actor.h"

extern void *const gArmorTypeUpdateCallbacks[];

void Armor_DispatchTypeUpdate(struct SceneCombatActor *actor)
{
    if (!(actor->flags & 0x80))
        Callback_InvokeActor(actor, gArmorTypeUpdateCallbacks[actor->kind]);
}
