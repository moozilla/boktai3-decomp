#include "effects/bursts/fragment_effect.h"

extern void (*const gFragmentEffectStateHandlers[])(void);

u32 FragmentEffect_UpdateManager(struct FragmentEffectPool *pool)
{
    struct Fragment *fragments = pool->fragments;
    s32 i;

    if (pool->occupied) {
        for (i = 0; i < 8; i++) {
            if (FragmentEffectPool_IsOccupied(pool, i))
                sub_08249240(pool, &fragments[i], gFragmentEffectStateHandlers[fragments[i].state]);
        }
    }
    return 0;
}
