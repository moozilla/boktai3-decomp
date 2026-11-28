#include "global.h"
#include "scene/collision/scene_stimulus.h"
#include "scene/collision/contact_position.h"
#include "global.h"
#include "scene/collision/scene_stimulus.h"
/* The word return contains a zero-extended 16-bit table tag. */
u32 SceneStimulus_GetTaggedPosition(struct ContactPosition *position, u32 inputIndex)
{
    s8 index = inputIndex;
    struct SceneStimulusState *state = gSceneStimulusState;
    if (state == NULL)
        return 0;
    position->x = state->stimuli[index].x;
    position->y = 0;
    position->z = state->stimuli[index].z;
    return state->stimuli[index].tag;
}
