#include "global.h"
#include "scene/collision/scene_stimulus.h"
u8 SceneStimulus_TestSquareOverlap(s32, s32, s32, s32, s32, s32);
s8 SceneStimulus_FindMatchingSlot(s32 x, s32 z, s32 range, u8 requiredFlags,
                                      u16 excludedTag, s32 startIndex)
{
    struct SceneStimulusState *state = gSceneStimulusState;
    s32 index;
    if (!state)
        return -1;
    for (index = startIndex; index < 8; index++) {
        struct SceneStimulus *slot = &state->stimuli[index];
        if (!(slot->flags & 4) && (!slot->tag || slot->tag != excludedTag)) {
            if (slot->flags & 0x80)
                return index;
            if ((s16)slot->id >= 0 && (slot->flags & requiredFlags) &&
                SceneStimulus_TestSquareOverlap(slot->x, slot->z, (s16)slot->id, x, z, range))
                return index;
        }
    }
    return -1;
}
