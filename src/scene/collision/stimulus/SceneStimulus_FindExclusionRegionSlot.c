#include "global.h"
#include "scene/collision/scene_stimulus.h"
s32 SceneStimulus_FindExclusionRegionSlot(struct SceneStimulusState *state, s32 id)
{
    s32 free = 16;
    s32 i;
    for (i = 0; i < 16; i++) {
        if (state->ids[i] == id)
            return i;
        if (state->ids[i] == 0)
            free = i;
    }
    return -free;
}
