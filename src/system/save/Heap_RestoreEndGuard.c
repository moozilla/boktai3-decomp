#include "global.h"
#include "engine/ram.h"
// Rewrites the heap end guard word when it no longer holds the guard value; companion of Heap_IsEndGuardValid

void Heap_RestoreEndGuard(void)
{
    u32 current;
    HEAP_READ_END_GUARD(current);
    if (current != HEAP_END_GUARD_VALUE)
        gHeapEndGuard = HEAP_END_GUARD_VALUE;
}
