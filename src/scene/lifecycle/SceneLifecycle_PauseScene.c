#include "engine/engine_pause.h"
#include "engine/video/render.h"
#include "engine/engine_pause_flags.h"

void MusicSlots_StopAllAndRetainResumable(void);

void SceneLifecycle_PauseScene(void)
{
    if (!Engine_PauseBits(1)) {
        MusicSlots_StopAllAndRetainResumable();
        Engine_SetPauseFlags(2);
    }
}
