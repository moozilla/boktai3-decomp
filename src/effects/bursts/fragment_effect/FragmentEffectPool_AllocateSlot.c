#include "effects/bursts/fragment_effect.h"
// claims the first unoccupied of eight fragment slots and records its index; called by FragmentEffect_Create

struct Fragment *FragmentEffectPool_AllocateSlot(struct FragmentEffectPool *pool)
{
    s32 i;
    struct Fragment *fragment;

    for (i = 0; i < 8; i++) {
        if (!FragmentEffectPool_IsOccupied(pool, i)) {
            pool->occupied |= 1 << i;
            fragment = &pool->fragments[i];
            fragment->slot = i;
            return fragment;
        }
    }
    return 0;
}
