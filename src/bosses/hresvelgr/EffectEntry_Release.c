#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "engine/ram.h"
#include "effects/shadows/scaled_shadow.h"

void HresvelgrMotion_SetEnabled(void *, u32);

void EffectEntry_Release(struct HresvelgrEffectEntry *entry)
{
    struct HresvelgrEffectManager *pool = gEffectPoolManager;

    if (entry) {
        s32 i;
        pool->activeCount--;
        for (i = 0; i < entry->trailCount; i++)
            HresvelgrMotion_SetEnabled(entry->trails[i], 1);
        entry->lifetime = 0;
        entry->sprite.flags |= 1;
        ScaledShadow_Disable(&entry->shadow);
    }
}
