#include "engine/math/scalar_approach.h"
// Array form of ScalarApproach_StepLinear over s16 values and targets with one step

void ScalarApproach_StepLinearArray(s16 *values, const s16 *targets, s32 step, s32 count)
{
    s16 *value = values;
    const s16 *target = targets;

    while (--count >= 0) {
        *value = ScalarApproach_Step(*value, *target, step);
        value++;
        target++;
    }
}
