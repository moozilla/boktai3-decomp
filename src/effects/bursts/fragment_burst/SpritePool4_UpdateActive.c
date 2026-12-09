#include "effects/bursts/fragment_burst.h"

// confidence=low: TimedSpritePool_UpdateActive for a pool of four 0x160-byte sprites.
void FragmentBurst_NoOpState(void);
void FragmentBurst_UpdateImpactAnimation(void *, struct FragmentBurst *);
void FragmentBurst_UpdateRadialAnimation(struct FragmentBurstPool *, struct FragmentBurst *);
void SpriteGroup_Release(struct FragmentBurstPool *, struct FragmentBurst *);
static void *sFragmentBurstStateHandlers[] = {
    FragmentBurst_NoOpState,
    FragmentBurst_UpdateImpactAnimation,
    FragmentBurst_UpdateRadialAnimation,
    SpriteGroup_Release,
};

s32 SpritePool4_UpdateActive(struct FragmentBurstPool *pool)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (FragmentBurstPool_IsOccupied(pool, i))
            sub_08249240(pool, &pool->bursts[i],
                         sFragmentBurstStateHandlers[pool->bursts[i].state]);
    }
    return 0;
}
