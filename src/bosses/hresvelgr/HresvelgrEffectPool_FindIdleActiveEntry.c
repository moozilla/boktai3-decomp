#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
#include "engine/ram.h"

struct HresvelgrEffectEntry *HresvelgrEffectPool_FindIdleActiveEntry(void)
{
    struct HresvelgrEffectManager *manager = gEffectPoolManager;
    struct HresvelgrEffectEntry *entry = manager->entries;
    s32 i;

    if (manager->activeCount >= 3)
        return NULL;
    for (i = 0; i < 3; entry++, i++) {
        if ((entry->sprite.flags & 1) && !entry->lifetime)
            return entry;
    }
    return NULL;
}
