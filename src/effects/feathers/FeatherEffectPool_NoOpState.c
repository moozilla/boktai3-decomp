#include "effects/feathers/feather_effect_pool.h"
// empty state-zero feather callback in gFeatherEffectStateHandlers; matches sibling FragmentBurst_NoOpState and DirectionalProjectile_NoOpState

/* State zero is the empty feather callback in gFeatherEffectStateHandlers. */
void FeatherEffectPool_NoOpState(struct FeatherPool *pool, struct Feather *feather)
{
}
