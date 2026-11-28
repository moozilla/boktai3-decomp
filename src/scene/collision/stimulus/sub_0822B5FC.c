#include "global.h"
#include "scene/collision/scene_stimulus.h"
u8 Terrain_IsPositionInBox(u16, void *);
u8 sub_0822B5FC(void *point)
{
    struct SceneStimulusState *state = gSceneStimulusState;
    s32 i;
    if (state != NULL)
        goto search;
    goto none;
found:
    return 1;
search:
    for (i = 0; i < 16; i++) {
        if (state->ids[i] > 0 && Terrain_IsPositionInBox((u16)state->ids[i], point))
            goto found;
    }
none:
    return 0;
}
