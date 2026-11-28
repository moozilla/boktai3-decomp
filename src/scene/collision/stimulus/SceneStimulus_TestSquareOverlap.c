#include "global.h"
int abs(int);

s32 SceneStimulus_TestSquareOverlap(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f)
{
    s32 x = abs(a - d);
    s32 y = abs(b - e);
    c += f;
    if (x < c && y < c)
        return 1;
    return 0;
}
