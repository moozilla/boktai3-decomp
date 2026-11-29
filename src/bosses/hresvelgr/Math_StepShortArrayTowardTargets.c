#include "global.h"
/* Math_StepShortArrayTowardTargets: Moves each signed halfword toward its target by a shared step without overshooting */

static inline s32 StepToward(s32 cur, s32 target, s32 step)
{
    s32 next, result;
    if (cur < target) {
        next = cur + step;
        if (next < target) {
            result = next;
            return result;
        }
        return target;
    }
    next = cur - step;
    result = target;
    if (next > result)
        result = next;
    return result;
}

static inline void StepArray(s32 step, s16 *cur, s16 *target, s32 count)
{
    while (--count >= 0) {
        *cur = StepToward(*cur, *target, step);
        cur++;
        target++;
    }
}

void Math_StepShortArrayTowardTargets(s16 *cur, s16 *target, s32 step, s32 count)
{
    StepArray(step, cur, target, count);
}
