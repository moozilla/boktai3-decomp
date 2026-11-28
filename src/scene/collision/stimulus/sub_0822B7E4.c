#include "global.h"
#include "scene/collision/scene_stimulus.h"
u8 SceneStimulus_TestSquareOverlap(s32, s32, s32, s32, s32, s32);
s8 sub_0822B7E4(s32 a, s32 b, s32 c, u8 mask, u16 value, s32 start)
{
    struct SceneStimulusState *state = gSceneStimulusState;
    s32 index;
    if (state != NULL)
        goto search;
    goto none;
found:
    return index;
search:
    for (index = start; index < 8; index++) {
        struct SceneStimulus *slot = &state->stimuli[index];
        if (!(slot->flags & 4) && (!slot->tag || slot->tag != value)) {
            if (slot->flags & 0x80)
                goto found;
            if ((s16)slot->id >= 0 && (slot->flags & mask) &&
                SceneStimulus_TestSquareOverlap(slot->x, slot->z, (s16)slot->id, a, b, c))
                goto found;
        }
    }
none:
    return -1;
}
