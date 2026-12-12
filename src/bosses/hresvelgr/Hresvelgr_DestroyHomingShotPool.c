#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "engine/ram.h"
#include "effects/shadows/scaled_shadow.h"

void Hresvelgr_DestroyHomingShotPool(void *task)
{
    struct HresvelgrEffectManager *pool = task;
    struct HresvelgrEffectEntry *entry = pool->entries;
    s32 i;

    for (i = 0; i < 3; entry++, i++) {
        if (entry->sprite.active) {
            Sprite_Remove(&entry->sprite);
            ScaledShadow_Destroy(&entry->shadow);
            Collider_Remove(&entry->collider);
        }
    }
    gEffectPoolManager = NULL;
}
