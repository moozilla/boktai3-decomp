#include "global.h"

s32 SceneCharacter_GetResourceVariant(u32 n)
{
    s32 t[40] = {
        0, 0, 0, 0, 0, 0, 1, 0, 1, 2, 0, 0, 1, 2, 2, 0, 1, 1, 0, 1,
        2, 0, 1, 0, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
    };
    s32 r;
    if (n <= 0x27)
        r = t[n];
    else
        r = -1;
    return r;
}
