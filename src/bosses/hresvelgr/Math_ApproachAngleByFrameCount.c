#include "engine/math/scalar_approach.h"
/* Math_ApproachAngleByFrameCount: Divides the shortest angular difference by the frame count with minimum movement and a snap threshold */

s32 Div(s32, s32);

enum {
    ANGLE_STEP_FRACTION_BITS = 6,
    ANGLE_STEP_UNIT = 1 << ANGLE_STEP_FRACTION_BITS,
    ANGLE_STEP_SNAP_LIMIT = 5,
};

s32 Math_ApproachAngleByFrameCount(s32 angle, s32 target, s32 frames)
{
    s32 cur = ScalarApproach_Unwrap(angle, target);
    s32 q = Div((target - cur) << ANGLE_STEP_FRACTION_BITS, frames);
    s32 step;
    if ((q < 0 ? -q : q) <= ANGLE_STEP_SNAP_LIMIT)
        return target;
    if (q > 0 && q < ANGLE_STEP_UNIT)
        q = ANGLE_STEP_UNIT;
    else if (q < 0 && q > -ANGLE_STEP_UNIT)
        q = -ANGLE_STEP_UNIT;
    if (q >= 0)
        step = q >> ANGLE_STEP_FRACTION_BITS;
    else
        step = -((-q) >> ANGLE_STEP_FRACTION_BITS);
    return cur + step;
}
