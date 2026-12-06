#include "global.h"
#include "engine/ram.h"
// Clears gFragmentManager; matches the ClearGlobal/ClearTaskPtr helpers that precede each particle manager

void ImpactFragmentManager_ClearGlobal(void)
{
    gFragmentManager = 0;
}
