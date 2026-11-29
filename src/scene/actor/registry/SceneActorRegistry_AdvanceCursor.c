#include "scene/actor/scene_actor_registry.h"
void SceneActorRegistry_AdvanceCursor(struct SceneActorRegistryManager *manager)
{
    if (!(manager->frame & 1)) {
        struct SceneActorRegistryNode *node = manager->cursor;
        if (node && node->actor) {
            struct SceneActorChaseTracking *tracking = &node->actor->base.tracking;
            u8 mask = 2;
            tracking->flags = mask | tracking->flags;
            manager->cursor = node->next;
        } else
            manager->cursor = gSceneActorRegistryNode;
    }
}
