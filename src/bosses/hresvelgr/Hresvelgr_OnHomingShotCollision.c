#include "bosses/hresvelgr/hresvelgr_effect_entry.h"

void Hresvelgr_OnHomingShotCollision(struct ContactCollider *self, struct ContactCollider *other,
                                     struct HresvelgrEffectEntry *entry)
{
    if (HresvelgrEffect_IsActive(entry))
        EffectEntry_Release(entry);
}
