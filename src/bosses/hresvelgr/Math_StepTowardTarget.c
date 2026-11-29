#include "global.h"

s32 Math_StepTowardTarget(s32 cur, s32 target, s32 step)
{
    s32 next, result;
    if (cur < target) {
        next = cur + step;
        if (next >= target)
            return target;
        result = next;
        return result;
    }
    next = cur - step;
    result = target;
    if (next > result)
        result = next;
    return result;
}
