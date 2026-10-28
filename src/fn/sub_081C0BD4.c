#include "global.h"
#include "ram.h"
/* Registry routine FB4A: 1 if the scene actor manager (gSceneActorManager) exists. */
s32 SceneActorManager_Exists(void)
{
    if (gSceneActorManager)
        return 1;
    return 0;
}
