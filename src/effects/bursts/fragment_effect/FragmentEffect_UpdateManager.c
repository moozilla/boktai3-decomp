#include "effects/bursts/fragment_effect.h"

void FragmentEffect_NoOp(void);
void FragmentEffect_GrowToFullSize(struct FragmentEffectPool *, struct Fragment *);
void FragmentEffect_UpdateOrbit(struct FragmentEffectPool *, struct Fragment *);
void FragmentEffect_ShrinkAndRemove(struct FragmentEffectPool *, struct Fragment *);
static void (*sFragmentEffectStateHandlers[])() = {
    FragmentEffect_NoOp,
    FragmentEffect_GrowToFullSize,
    FragmentEffect_UpdateOrbit,
    FragmentEffect_ShrinkAndRemove,
};

u32 FragmentEffect_UpdateManager(struct FragmentEffectPool *pool)
{
    struct Fragment *fragments = pool->fragments;
    s32 i;

    if (pool->occupied) {
        for (i = 0; i < 8; i++) {
            if (FragmentEffectPool_IsOccupied(pool, i))
                sub_08249240(pool, &fragments[i], sFragmentEffectStateHandlers[fragments[i].state]);
        }
    }
    return 0;
}
