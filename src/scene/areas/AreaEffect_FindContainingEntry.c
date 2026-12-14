#include "global.h"
#include "scene/areas/area_effect.h"

s32 AreaEffect_FindContainingEntry(struct ContactPosition *position)
{
    struct AreaEffectManager *manager = gAreaEffectManager;
    s32 i;
    if (!manager)
        return -1;
    for (i = 0; i < manager->count; i++) {
        if (manager->entries[i].enabled && position->x >= manager->entries[i].xMin &&
            position->z >= manager->entries[i].zMin && position->x <= manager->entries[i].xMax &&
            position->z <= manager->entries[i].zMax)
            return i;
    }
    return -1;
}
