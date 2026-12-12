#include "global.h"
#include "engine/ewram_layout.h"
#include "engine/ram.h"

void Heap_RestoreEndGuard(void)
{
    if (EWRAM_SYSTEM_WORDS[0] != HEAP_END_GUARD_VALUE)
        EWRAM_SYSTEM_WORDS[0] = HEAP_END_GUARD_VALUE;
}
