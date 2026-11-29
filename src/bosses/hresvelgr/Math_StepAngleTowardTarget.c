#include "global.h"
/* Math_StepAngleTowardTarget: Steps along the shortest angular difference without overshooting the target */

static inline s32 AngleNear(s32 angle, s32 ref)
{
    s16 d = (angle - ref) & 0xff;
    if (d > 128)
        d -= 256;
    return ref + d;
}

s32 Math_StepAngleTowardTarget(s32 angle, s32 target, s32 step)
{
    s32 cur = AngleNear(angle, target);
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
