#include "engine/math/scalar_approach.h"
s32 Div(s32, s32);
void sub_0819B69C(s16 *values, const s16 *targets, s32 count, s32 divisor)
{
    s16 *v = values;
    const s16 *t = targets;
    while (--count >= 0) {
        s32 cur = *v;
        s32 target = *t;
        s32 near = ScalarApproach_Unwrap(cur, target);
        s32 d = Div((target - near) << 6, divisor);
        s32 step, result;
        if (abs(d) <= 5) {
            result = target;
        } else {
            if (d > 0 && d < 64)
                d = 64;
            else if (d < 0 && d > -64)
                d = -64;
            if (d >= 0)
                step = d >> 6;
            else
                step = -(-d >> 6);
            result = near + step;
        }
        *v = result;
        v++;
        t++;
    }
}
