#include "global.h"
void SceneStimulus_Post(s16, s16, s16, s16, u8, u32);
void SceneStimulus_AddUntagged(s16 a, s16 b, s16 c, s16 d, u8 e)
{
    SceneStimulus_Post(a, b, c, d, e, 0);
}
