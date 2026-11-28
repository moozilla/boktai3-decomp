#include "global.h"
#include "scene/areas/area_effect.h"

s32 AreaEffect_FindContainingEntry(struct SceneVec *position)
{
    struct AreaEffectManager *manager = gAreaEffectManager;
    s32 i;
    if (manager)
        goto search;
    goto none;
found:
    return i;
search:
    for (i = 0; i < manager->count; i++) {
        if (manager->entries[i].enabled) {
            if (position->x >= manager->entries[i].xMin &&
                position->z >= manager->entries[i].zMin &&
                position->x <= manager->entries[i].xMax && position->z <= manager->entries[i].zMax)
                goto found;
        }
    }
none:
    return -1;
}
