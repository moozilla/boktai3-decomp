#include "global.h"
#include "bosses/hresvelgr/hresvelgr_effect_entry.h"

void Hresvelgr_OnHomingShotCollision(u32 a, u32 b, struct HresvelgrEffectEntry *entry)
{
    if (entry->delay) {
        EffectEntry_Release(entry);
    }
}
