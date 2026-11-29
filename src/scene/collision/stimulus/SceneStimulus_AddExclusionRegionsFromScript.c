#include "global.h"
#include "scene/collision/scene_stimulus.h"
u32 Script_SeekToKeyword(u32);
s32 Script_GetValue(void);
u8 *Script_GetPc(void);
s32 SceneStimulus_FindExclusionRegionSlot(struct SceneStimulusState *, s32);
/* Keyword 0x61: add each listed id that is not in the table yet (a negative
 * result is the free slot, as -1 - index). */
void SceneStimulus_AddExclusionRegionsFromScript(void)
{
    struct SceneStimulusState *state = gSceneStimulusState;
    if (state && Script_SeekToKeyword('a')) {
        while (Script_GetPc()) {
            s32 id = Script_GetValue();
            s32 slot = SceneStimulus_FindExclusionRegionSlot(state, id);
            if (slot < 0)
                state->ids[-slot] = id;
        }
    }
}
