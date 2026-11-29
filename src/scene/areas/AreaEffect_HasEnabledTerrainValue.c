#include "global.h"
#include "scene/areas/area_effect.h"

s32 AreaEffect_HasEnabledTerrainValue(u32 value)
{
    struct AreaEffectManager *manager = gAreaEffectManager;
    s32 i;
    if (!manager || !manager->count)
        return 0;
    for (i = 0; i < manager->count; i++) {
        if (manager->entries[i].enabled && manager->entries[i].cachedValue == value)
            return 1;
    }
    return 0;
}
