#include "bosses/nidhoggr/nidhoggr_effect_pool.h"

void Nidhoggr_DestroySpriteEffect(struct NidhoggrSmallEffect *effect)
{
    Sprite_Remove(&effect->sprite);
}
