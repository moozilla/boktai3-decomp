#include "global.h"
#include "engine/video/render.h"
// When no other pause flag is set pauses the scene or resumes it if flag 2 (paused) is set
void SceneLifecycle_PauseScene(void);
void SceneLifecycle_ResumeScene(void);

void SceneLifecycle_TogglePause(void)
{
    u32 flags = gEnginePauseFlags;
    if (!(flags & ~2)) {
        if (!(flags & 2))
            SceneLifecycle_PauseScene();
        else
            SceneLifecycle_ResumeScene();
    }
}
