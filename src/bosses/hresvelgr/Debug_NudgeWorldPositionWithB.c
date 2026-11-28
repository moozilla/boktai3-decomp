#include "global.h"
void HresvelgrDebug_NudgeScreenPositionWithB(s16 *);
static inline s32 shift(s32 x, s32 n)
{
    s32 r;
    if (x >= 0)
        r = x >> n;
    else
        r = -((-x) >> n);
    return r;
}
void Debug_NudgeWorldPositionWithB(s16 *position)
{
    s32 a2;
    s16 *q2;
    s16 v[3];
    s32 y = position[1];
    s16 *q = v;
    s32 x = position[0], z = position[2];
    s32 a, b, b1;
    q[0] = shift((x - z) * 3, 5);
    a = shift((x + z) * 3, 5);
    b1 = shift(position[1] * 3, 5);
    q[1] = a - b1;
    q[2] = a + b1;
    q2 = v;
    HresvelgrDebug_NudgeScreenPositionWithB(v);
    a2 = v[0];
    b = q2[1];
    position[0] = shift(((a2 + b) << 5) / 3 + y, 1);
    position[1] = y;
    position[2] = shift(((b - a2) << 5) / 3 + y, 1);
}
