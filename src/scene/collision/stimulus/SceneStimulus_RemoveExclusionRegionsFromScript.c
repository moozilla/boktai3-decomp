#include "global.h"
#include "scene/collision/scene_stimulus.h"
u32 Script_SeekToKeyword(u32);
s32 Script_GetValue(void);
u8 *Script_GetPc(void);
s32 SceneStimulus_FindExclusionRegionSlot(struct SceneStimulusState *, s32);
/* Keyword 0x61: clear each listed id from the table. */
void SceneStimulus_RemoveExclusionRegionsFromScript(void)
{
    struct SceneStimulusState *state = gSceneStimulusState;
    if (state && Script_SeekToKeyword('a')) {
        while (Script_GetPc()) {
            s32 slot = SceneStimulus_FindExclusionRegionSlot(state, Script_GetValue());
            if (slot >= 0)
                state->ids[slot] = 0;
        }
    }
}
