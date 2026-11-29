#include "global.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_effect_entry.h"
/* Effect pool family names and field interpretations are tentative. */
struct HresvelgrEffectEntry *HresvelgrEffectPool_FindIdleActiveEntry(void)
{
    struct HresvelgrEffectManager *manager = gEffectPoolManager;
    struct HresvelgrEffectEntry *entry = manager->entries;
    s32 i;
    if (manager->activeCount > 2)
        return NULL;
    for (i = 0; i < 3; entry++, i++) {
        if ((entry->flags & 1) && entry->delay == 0)
            return entry;
    }
    return NULL;
}
