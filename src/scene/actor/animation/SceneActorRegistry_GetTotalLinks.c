#include "scene/actor/scene_actor_script.h"
s32 SceneActorRegistry_GetTotalLinks(void)
{
    return gSceneActorRegistryManager ? gSceneActorRegistryManager->totalLinks : 0;
}
