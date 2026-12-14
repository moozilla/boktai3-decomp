#include "scene/actor/scene_actor_script.h"
s32 SceneActorScript_GetManagerField62(void)
{
    return gSceneActorRegistryManager ? gSceneActorRegistryManager->totalLinks : 0;
}
