#include "engine/math/scalar_approach.h"
// Unwraps the angle to the turn nearest the target then steps linearly toward it (docs linear angle step)

s32 ScalarApproach_StepLinearAngle(s32 current, s32 target, s32 step)
{
    return ScalarApproach_Step(ScalarApproach_Unwrap(current, target), target, step);
}
