#include "global.h"
#include "link/session/session_save.h"

void SceneLifecycle_InitFrameCounterPointer(void)
{
    gSessionState = &gSessionSaveStorage;
}
