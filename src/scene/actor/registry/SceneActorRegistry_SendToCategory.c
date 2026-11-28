#include "scene/actor/scene_actor_registry.h"
void SceneActorRegistry_SendToCategory(u8 category, void *data)
{
    struct SceneActorRegistryNode *node;
    node = gSceneActorRegistryNode;
    if (!node)
        return;
    for (; node->next; node = node->next) {
        struct ChaseActor *actor = node->actor;
        if (actor->base.category == category && actor->base.onMessage)
            actor->base.onMessage(actor, data);
    }
}
