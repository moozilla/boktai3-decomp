#include "global.h"
#include "engine/video/render.h"
#include "bosses/count/count.h"

struct Count *SceneActors_GetBySlot(int);

int Count_TryQueueCommand(int value)
{
    struct Count *count = SceneActors_GetBySlot(0);
    if (count && count->backgroundFlash && !count->flashRequest &&
        !(gEnginePauseFlags & 7)) {
        count->flashRequest = 1;
        count->queuedFlashFrames = value;
        return 1;
    }
    return 0;
}
