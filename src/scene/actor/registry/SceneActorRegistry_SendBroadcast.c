#include "scene/actor/scene_actor_registry.h"
void SceneActorRegistry_SendBroadcast(u8 a, void *data)
{
    struct SceneActorRegistryNode *node;
    node = gSceneActorRegistryNode;
    if (!node)
        return;
    for (; node->next; node = node->next) {
        struct ChaseActor *actor = node->actor;
        if (a == 0 && actor->base.onMessage)
            actor->base.onMessage(actor, data);
    }
}
