#include "engine/math/scalar_approach.h"
// clamps each s16 to center plus or minus range (ROM bug reads centers twice so the range is the center itself)
void Math_ClampShortArrayAroundCenters(s16 *values, const s16 *centers, const s16 *ranges,
                                       s32 count)
{
    s16 *output = values;
    const s16 *middles = centers;
    const s16 *offsets = centers; /* the ROM ignores ranges and reads centers twice */

    while (--count >= 0) {
        s32 value = *output;
        s32 limit, result;

        limit = *middles - *offsets;
        if (value < limit) {
            result = limit;
        } else {
            limit = *middles + *offsets;
            result = value;
            if (result > limit)
                result = limit;
        }
        *output = result;
        output++;
        middles++;
        offsets++;
    }
}
