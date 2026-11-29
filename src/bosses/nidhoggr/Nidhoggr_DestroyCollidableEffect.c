#include "bosses/nidhoggr/nidhoggr_effect_pool.h"

void Nidhoggr_DestroyCollidableEffect(struct NidhoggrOwnedEffect *effect)
{
    Collider_Remove(&effect->bodyCollider);
    Sprite_Remove(&effect->sprite);
}
