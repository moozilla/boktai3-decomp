#include "global.h"
#include "scene/areas/area_effect.h"

s32 AreaEffect_IsPositionCovered(struct ContactPosition *position)
{
    struct AreaEffectManager *manager = gAreaEffectManager;
    s32 i;
    if (!manager)
        return 0;
    for (i = 0; i < manager->count; i++) {
        if (manager->entries[i].enabled && position->x >= manager->entries[i].xMin &&
            position->z >= manager->entries[i].zMin && position->x <= manager->entries[i].xMax &&
            position->z <= manager->entries[i].zMax)
            return 1;
    }
    return 0;
}
