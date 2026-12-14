#include "global.h"
#include "engine/video/render.h"
#include "bosses/count/count.h"

struct Count *SceneActors_GetBySlot(int);
int Script_GetKeywordValue(int, int);

void Count_QueueDefaultCommand(void)
{
    struct Count *count = SceneActors_GetBySlot(0);
    if (count && count->backgroundFlash) {
        int stop = Script_GetKeywordValue('s', 0);
        int alternate = Script_GetKeywordValue('h', 0);
        if (!count->flashRequest) {
            if (stop)
                count->flashRequest = 3;
            else if (alternate)
                count->flashRequest = 1;
            else
                count->flashRequest = 2;
            count->queuedFlashFrames = 0;
        }
    }
}
