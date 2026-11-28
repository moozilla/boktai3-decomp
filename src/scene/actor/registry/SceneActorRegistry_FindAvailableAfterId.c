#include "scene/actor/scene_actor_init_actor.h"
#include "scene/actor/scene_actor_registry.h"
struct ChaseActor *SceneActorRegistry_FindAvailableAfterId(u32 id)
{
    struct SceneActorRegistryNode *node = gSceneActorRegistryNode;
    struct ChaseActor *actor = node->actor;
    while (actor) {
        if (!(MonsterInit_GetBehaviorFlags(actor) & 1) && !id)
            return actor;
        if (actor->base.body.id == id)
            id = 0;
        node = node->next;
        actor = node->actor;
    }
    return NULL;
}
