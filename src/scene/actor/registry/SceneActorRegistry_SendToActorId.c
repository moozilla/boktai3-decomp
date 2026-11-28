#include "scene/actor/scene_actor_registry.h"
void SceneActorRegistry_SendToActorId(u8 category, void *data, u16 id)
{
    struct SceneActorRegistryNode *node;
    node = gSceneActorRegistryNode;
    if (!node)
        return;
    for (; node->next; node = node->next) {
        struct ChaseActor *actor = node->actor;
        if (actor->base.category == category && actor->base.body.id == id &&
            actor->base.onMessage) {
            actor->base.onMessage(actor, data);
            return;
        }
    }
}
