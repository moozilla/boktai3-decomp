#include "global.h"
// Returns the Math_Atan2 heading from point a to point b
s32 Math_Atan2(s32, s32);
s32 Otenko_GetAngleBetween(s32 *a, s32 *b)
{
    return Math_Atan2(b[0] - a[0], b[1] - a[1]);
}
