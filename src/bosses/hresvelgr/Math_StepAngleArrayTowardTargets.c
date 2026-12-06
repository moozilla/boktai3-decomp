#include "engine/math/scalar_approach.h"
// array form of Math_StepAngleTowardTarget: unwraps each angle and steps it by a fixed amount
void Math_StepAngleArrayTowardTargets(s16 *values, const s16 *targets, s32 count, s32 step)
{
    s16 *v = values;
    const s16 *t = targets;
    while (--count >= 0) {
        *v = ScalarApproach_Step(ScalarApproach_Unwrap(*v, *t), *t, step);
        v++;
        t++;
    }
}