#include "engine/video/render.h"
#include "engine/engine_pause_flags.h"

void Sound_ResumePersistentSongs(void);

void SceneLifecycle_ResumeScene(void)
{
    Sound_ResumePersistentSongs();
    Engine_ClearPauseFlags(2);
}
