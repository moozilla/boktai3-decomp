#include "global.h"
#include "engine/runtime.h"

void SceneLifecycle_InitFrameCounterPointer(void)
{
    gSessionState = (struct SessionSave *)0x030025C0;
}
