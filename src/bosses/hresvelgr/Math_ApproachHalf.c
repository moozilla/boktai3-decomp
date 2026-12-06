#include "engine/math/scalar_approach.h"
// wrapper over ScalarApproach_Half; precedes Math_ApproachEighth and Math_ApproachSixteenth

s32 Math_ApproachHalf(s32 current, s32 target)
{
    return ScalarApproach_Half(current, target);
}
