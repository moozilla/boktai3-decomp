#include "global.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/scene_body_registry.h"

void SceneBody_AppendToRegistry(struct SceneActorBody *body)
{
    struct SceneBodyRegistry *registry = gSceneBodyRegistry;
    if (registry != NULL) {
        if (registry->first == NULL) {
            registry->first = body;
            registry->last = body;
            body->prev = NULL;
            body->next = NULL;
        } else {
            struct SceneActorBody *last = registry->last;
            last->next = body;
            body->prev = last;
            body->next = NULL;
            registry->last = body;
        }
    }
}
