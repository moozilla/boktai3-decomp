#include "global.h"
#include "engine/runtime.h"

void System_ShutdownAndSoftReset(void);

void SceneLifecycle_RequestRestart(u32 a)
{
    if (a == 0)
        gSceneTransitionFlags = 0x140;
    else
        System_ShutdownAndSoftReset();
}
