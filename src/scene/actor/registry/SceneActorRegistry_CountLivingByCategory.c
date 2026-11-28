#include "scene/actor/scene_actor_init_actor.h"
#include "scene/actor/scene_actor_registry.h"
struct SceneActorRegistryManager *SceneActorRegistry_GetManager(void);
s32 SceneActorRegistry_CountLivingByCategory(s32 category)
{
    struct SceneActorRegistryNode *node;
    struct ChaseActor *actor;
    s32 count;
    SceneActorRegistry_GetManager();
    node = gSceneActorRegistryNode;
    actor = node->actor;
    count = 0;
    while (actor) {
        if (actor->base.health > 0 &&
            !(MonsterInit_GetStatusFlags(actor) & ROOM_ACTOR_STATUS_INACTIVE) &&
            actor->base.category == category)
            count++;
        node = node->next;
        actor = node->actor;
    }
    return count;
}
