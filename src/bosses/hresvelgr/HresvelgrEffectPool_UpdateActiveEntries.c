#include "bosses/hresvelgr/hresvelgr_effect_entry.h"

void HresvelgrEffectPool_UpdateActiveEntries(void *task)
{
    struct HresvelgrEffectManager *pool = task;
    s32 i;
    struct HresvelgrEffectEntry *entry = pool->entries;
    u32 unused[2];

    /* This stack clear has no subsequent read. */
    ZeroFill8(unused);
    for (i = 0; i < 3; entry++, i++) {
        if (HresvelgrEffect_IsActive(entry)) {
            HresvelgrEffectPool_UpdateEntry(pool, entry);
            entry->frame++;
        }
    }
}
