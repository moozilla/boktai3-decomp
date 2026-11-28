#include "scene/actor/scene_actor_init_actor.h"
#include "scene/actor/scene_actor_registry.h"
struct SceneActorRegistryManager *SceneActorRegistry_GetManager(void);
struct ChaseActor *SceneActorRegistry_FindLiving(u32 unusedCategory)
{
    struct SceneActorRegistryNode *node;
    struct ChaseActor *actor;
    SceneActorRegistry_GetManager();
    node = gSceneActorRegistryNode;
    actor = node->actor;
    while (actor) {
        if (actor->base.health > 0 &&
            !(MonsterInit_GetStatusFlags(actor) & ROOM_ACTOR_STATUS_INACTIVE))
            return actor;
        node = node->next;
        actor = node->actor;
    }
    return NULL;
}
