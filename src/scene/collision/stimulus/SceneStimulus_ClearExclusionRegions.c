#include "scene/collision/scene_stimulus.h"

void SceneStimulus_ClearExclusionRegions(void)
{
    struct SceneStimulusState *state = gSceneStimulusState;
    if (state) {
        s32 i;
        for (i = 0; i < 16; i++)
            state->ids[i] = 0;
    }
}
