#include "global.h"

s32 SceneCharacter_GetPaletteIndex(u32 n)
{
    s32 byKind[40] = {
        936, 945, 738, 806, 815, 937, 937, 946, 947, 948, 921, 922, 922, 923,
        924, 917, 919, 920, 816, 816, 818, 820, 820, 408, 408, 52,  924, 924,
        924, 924, 924, 924, 924, 924, 924, 924, 924, 924, 924, 648,
    };
    s32 result;
    if (n <= 0x27)
        result = byKind[n];
    else
        result = -1;
    return result;
}
