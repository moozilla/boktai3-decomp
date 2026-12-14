#include "global.h"
#include "scene/collision/scene_body_registry.h"
u32 SceneBody_InitRegistry(struct SceneBodyRegistry *registry)
{
    gSceneBodyRegistry = registry;
    registry->first = 0;
    registry->last = 0;
    return 0;
}
