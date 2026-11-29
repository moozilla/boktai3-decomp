#include "engine/math/scalar_approach.h"
void sub_0819B410(s16 *values, const s16 *centers, const s16 *ranges, s32 count)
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
