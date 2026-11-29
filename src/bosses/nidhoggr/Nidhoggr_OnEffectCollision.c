#include "bosses/nidhoggr/nidhoggr_effect_pool.h"

void Nidhoggr_OnEffectCollision(u32 first, u32 second, struct NidhoggrOwnedEffect *effect)
{
    effect->state = 0xff;
}
