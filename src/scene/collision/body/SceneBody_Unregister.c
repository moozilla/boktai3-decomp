#include "global.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/scene_body_registry.h"

struct SceneActorBody *SceneBody_FindByPointer(struct SceneActorBody *);
s32 SceneBody_Unregister(struct SceneActorBody *body)
{
    struct SceneBodyRegistry *registry = gSceneBodyRegistry;
    if (registry == NULL || body == NULL || SceneBody_FindByPointer(body) == NULL)
        return 0;
    if (body->prev == NULL)
        registry->first = body->next;
    else
        body->prev->next = body->next;
    if (body->next == NULL)
        registry->last = body->prev;
    else
        body->next->prev = body->prev;
    return 1;
}
