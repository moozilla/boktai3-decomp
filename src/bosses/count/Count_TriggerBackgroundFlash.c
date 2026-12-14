#include "global.h"
#include "engine/video/render.h"
#include "bosses/count/count.h"

struct Count *SceneActors_GetBySlot(int);
int Script_GetKeywordValue(int, int);
void SceneActors_StopBackgroundFlash(void *);
void BackgroundFlash_BeginAlternating(void *);
void BackgroundFlash_BeginAppearance(void *);

void Count_TriggerBackgroundFlash(void)
{
    struct Count *count = SceneActors_GetBySlot(0);
    if (count && count->backgroundFlash) {
        int stop = Script_GetKeywordValue('s', 0);
        int alternate = Script_GetKeywordValue('h', 0);
        if (stop)
            SceneActors_StopBackgroundFlash(count);
        else if (alternate)
            BackgroundFlash_BeginAlternating(count->backgroundFlash);
        else
            BackgroundFlash_BeginAppearance(count->backgroundFlash);
    }
}
