#include "global.h"
s32 AnimatedParticle_PriorityFromFlags(s32 flags)
{
    s32 priority;
    s32 result;

    flags &= 0xf000;
    flags >>= 12;
    priority = flags - 1;
    result = 2;
    if (priority >= 0 && priority <= 3)
        result = priority;
    return result;
}
