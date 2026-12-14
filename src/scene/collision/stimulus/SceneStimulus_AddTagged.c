#include "global.h"
void SceneStimulus_Post(s16, s16, s16, s16, u8, u16);
void SceneStimulus_AddTagged(s16 x, s16 z, s16 id, s16 range, u8 flags, u16 tag)
{
    SceneStimulus_Post(x, z, id, range, flags, tag);
}
