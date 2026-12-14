#include "global.h"
s8 SceneStimulus_FindMatchingSlot(u32, u32, u32, u8, u16, u32);
s8 SceneStimulus_FindOverlapFromIndex(u32 x, u32 z, u32 range, u8 requiredFlags, u16 excludedTag,
                                       u32 startIndex)
{
    return SceneStimulus_FindMatchingSlot(x, z, range, requiredFlags, excludedTag, startIndex);
}
