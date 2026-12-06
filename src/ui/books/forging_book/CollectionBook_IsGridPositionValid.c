#include "global.h"
u32 CollectionBook_IsGridPositionValid(u32 a, s32 b, s32 c)
{
    if (a <= 4 && b >= 0 && b <= 1) {
        s32 cell = c * 10 + b * 5 + a;
        if (cell <= 9)
            return 1;
    }
    return 0;
}
