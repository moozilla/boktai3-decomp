#include "global.h"
// Adds two three-component vectors into the output
void Otenko_AddVec3(s32 *out, s32 *a, s32 *b)
{
    out[0] = a[0] + b[0];
    out[1] = a[1] + b[1];
    out[2] = a[2] + b[2];
}
