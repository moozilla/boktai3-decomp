#include "scene/collision/scene_stimulus_untagged.h"

void SceneStimulus_AddUntagged(s16 x, s16 z, s16 id, s16 range, u8 flags)
{
    SceneStimulus_PostUntagged(x, z, id, range, flags);
}
