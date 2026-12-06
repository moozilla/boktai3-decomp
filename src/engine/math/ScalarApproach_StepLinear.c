#include "engine/math/scalar_approach.h"
// Moves a scalar toward a target by a fixed step (docs/SCALAR_APPROACH.md linear scalar step)

s32 ScalarApproach_StepLinear(s32 current, s32 target, s32 step)
{
    return ScalarApproach_Step(current, target, step);
}
