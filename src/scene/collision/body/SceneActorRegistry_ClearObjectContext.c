#include "global.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/scene_body_registry.h"

void SceneActorRegistry_ClearObjectContext(void)
{
    gSceneBodyRegistry = NULL;
}
