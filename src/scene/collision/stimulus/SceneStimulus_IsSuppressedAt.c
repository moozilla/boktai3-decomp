#include "global.h"
#include "scene/collision/scene_stimulus.h"
u8 Terrain_IsPositionInBox(u16, void *);
u8 SceneStimulus_IsSuppressedAt(struct ContactPosition *point)
{
    struct SceneStimulusState *state = gSceneStimulusState;
    s32 i;
    if (!state)
        return 0;
    for (i = 0; i < 16; i++) {
        if (state->ids[i] > 0 && Terrain_IsPositionInBox((u16)state->ids[i], point))
            return 1;
    }
    return 0;
}
