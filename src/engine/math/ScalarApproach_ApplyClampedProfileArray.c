#include "engine/math/scalar_approach.h"
/* ScalarApproach_ApplyClampedProfileArray: Applies one indexed scalar coefficient profile to each value and target pair */
void ScalarApproach_ApplyClampedProfileArray(s16 *values, const s16 *targets, s32 profile,
                                             s32 count)
{
    s16 *current;
    const s16 *target;
    if (profile > 15)
        profile = 15;
    profile = ScalarApproach_ProfileCoefficient(profile);
    current = values;
    target = targets;
    while (--count >= 0) {
        *current = ScalarApproach_Profile(*current, *target, profile);
        ++current;
        ++target;
    }
}
