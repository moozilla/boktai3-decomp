#include "global.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/scene_body_registry.h"

struct SceneActorBody *SceneBody_FindById(u16 id)
{
    struct SceneActorBody *body;
    if (!gSceneBodyRegistry)
        return NULL;
    for (body = gSceneBodyRegistry->first; body; body = body->next) {
        if (body->id == id)
            return body;
    }
    return NULL;
}
