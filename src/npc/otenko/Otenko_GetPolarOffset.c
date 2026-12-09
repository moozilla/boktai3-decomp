#include "global.h"
// Writes cos and sin of an angle times radius into an output pair using the sine table
extern const s16 gSineTable[];
void Otenko_GetPolarOffset(s32 *out, s32 angle, s32 radius)
{
    out[0] = gSineTable[(angle + 0x40) & 0xff] * radius;
    out[1] = gSineTable[angle & 0xff] * radius;
}
