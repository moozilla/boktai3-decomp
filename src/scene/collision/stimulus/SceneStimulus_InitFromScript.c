#include "global.h"
#include "scene/collision/scene_stimulus.h"
u32 Script_SeekToKeyword(u32);
u32 Script_GetValue(void);
u32 Script_GetPc(void);
void SceneStimulus_AgeSlots(void);
u32 SceneStimulus_InitFromScript(struct SceneStimulusState *state)
{
    if (Script_SeekToKeyword('a')) {
        s32 *id = state->ids;
        while (Script_GetPc())
            *id++ = Script_GetValue();
    }
    SceneStimulus_AgeSlots();
    gSceneStimulusState = state;
    return 1;
}
