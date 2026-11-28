#include "global.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/scene_body_registry.h"

struct SceneActorBody *SceneBody_FindByPointer(struct SceneActorBody *target)
{
    struct SceneActorBody *body;
    if (!gSceneBodyRegistry)
        return NULL;
    for (body = gSceneBodyRegistry->first; body; body = body->next) {
        if (body == target)
            return body;
    }
    return NULL;
}
