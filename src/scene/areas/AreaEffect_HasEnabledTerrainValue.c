#include "global.h"
#include "scene/areas/area_effect.h"

s32 AreaEffect_HasEnabledTerrainValue(u32 value)
{
    struct AreaEffectManager *manager = gAreaEffectManager;
    s32 i;
    if (!manager)
        goto none;
    if (manager->count)
        goto search;
    goto none;
found:
    return 1;
search:
    for (i = 0; i < manager->count; i++) {
        if (manager->entries[i].enabled && manager->entries[i].cachedValue == value)
            goto found;
    }
none:
    return 0;
}
