#include "global.h"
// Posts a stimulus with flags 1 and tag 0; uncalled sibling of SceneStimulus_AddUntagged
void SceneStimulus_Post(s16, s16, s16, s16, s32, s32);

void SceneStimulus_AddWithDefaultFlags(s16 a, s16 b, s16 c, s16 d)
{
    SceneStimulus_Post(a, b, c, d, 1, 0);
}
