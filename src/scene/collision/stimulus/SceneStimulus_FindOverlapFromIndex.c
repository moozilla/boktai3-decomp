#include "global.h"
s8 SceneStimulus_FindMatchingSlot(u32, u32, u32, u8, u16, u32);
s8 SceneStimulus_FindOverlapFromIndex(u32 a, u32 b, u32 c, u8 d, u16 e, u32 f)
{
    return SceneStimulus_FindMatchingSlot(a, b, c, d, e, f);
}
