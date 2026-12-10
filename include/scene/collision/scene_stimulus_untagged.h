#ifndef GUARD_SCENE_STIMULUS_UNTAGGED_H
#define GUARD_SCENE_STIMULUS_UNTAGGED_H

#include "global.h"

void SceneStimulus_Post(s16 x, s16 z, s16 id, s16 range, u8 flags, u16 tag);

static inline void SceneStimulus_PostUntagged(s16 x, s16 z, s16 id, s16 range, u8 flags)
{
    SceneStimulus_Post(x, z, id, range, flags, 0);
}

#endif
