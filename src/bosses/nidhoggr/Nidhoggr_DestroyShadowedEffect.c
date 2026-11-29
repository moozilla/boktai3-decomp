#include "bosses/nidhoggr/nidhoggr_effect_pool.h"

void ScaledShadow_Destroy(void *);

void Nidhoggr_DestroyShadowedEffect(struct NidhoggrOwnedEffect *effect)
{
    Collider_Remove(&effect->bodyCollider);
    Sprite_Remove(&effect->sprite);
    ScaledShadow_Destroy(effect->shadow);
}
