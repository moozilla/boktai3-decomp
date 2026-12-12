#include "monsters/armor/scene_combat_actor.h"

s32 SceneMessages_RegisterReceiver(struct SceneMessageReceiver *, s32, s32);

struct SceneCombatActor *Armor_Create(u16 actorId, u16 parameter)
{
    struct SceneCombatActor *actor = Task_Create(8, sizeof(*actor));
    if (actor) {
        actor->actorId = actorId;
        Task_SetCallbacks(actor, (void (*)(void *))Armor_Update, (void (*)(void *))Armor_Destroy);
        if (Armor_InitFromScript(actor, actorId, parameter) < 0) {
            Task_Kill(actor);
            return NULL;
        }
        SceneMessages_RegisterReceiver(&actor->messages, actor->actorId, 3);
    }
    return actor;
}
