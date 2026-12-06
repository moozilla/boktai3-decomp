#include "global.h"
// unreferenced pair of empty 16-iteration loops (bodies compiled out)

void Storage_StrippedLoop16Pair(void)
{
    s32 i;
    for (i = 0; i < 16; i++)
        ;
    for (i = 0; i < 16; i++)
        ;
}
