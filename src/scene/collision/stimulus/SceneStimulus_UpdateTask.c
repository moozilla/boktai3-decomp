#include "global.h"
void SceneStimulus_AgeSlots(void);
u32 SceneStimulus_UpdateTask(void)
{
    SceneStimulus_AgeSlots();
    return 1;
}
