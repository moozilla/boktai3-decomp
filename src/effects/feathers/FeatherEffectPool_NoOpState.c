#include "effects/feathers/feather_effect_pool.h"
// empty state-zero feather callback in gUnk_086107A0; matches sibling FragmentBurst_NoOpState and DirectionalProjectile_NoOpState

/* State zero is the empty feather callback in gUnk_086107A0. */
void FeatherEffectPool_NoOpState(struct FeatherPool *pool, struct Feather *feather)
{
}
