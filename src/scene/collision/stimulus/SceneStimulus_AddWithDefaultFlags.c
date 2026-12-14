#include "global.h"
// Posts a stimulus with flags 1 and tag 0; uncalled sibling of SceneStimulus_AddUntagged
void SceneStimulus_Post(s16, s16, s16, s16, s32, s32);

void SceneStimulus_AddWithDefaultFlags(s16 x, s16 z, s16 id, s16 range)
{
    SceneStimulus_Post(x, z, id, range, 1, 0);
}
