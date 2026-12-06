#include "engine/math/scalar_approach.h"
// wrapper over ScalarApproach_Shift2 (quarter step); between Math_ApproachHalf and Math_ApproachEighth

s32 Math_ApproachQuarter(s32 current, s32 target)
{
    return ScalarApproach_Shift2(current, target);
}
