#include "global.h"
#include "engine/ewram_layout.h"
#include "engine/ram.h"

u32 Heap_IsEndGuardValid(void)
{
    if (EWRAM_SYSTEM_WORDS[0] == HEAP_END_GUARD_VALUE)
        return 1;
    return 0;
}
