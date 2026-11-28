#include "objects/solar_roots/solar_root.h"

s32 SolarRoot_FindNearestEntryDistance(struct SolarRootManager *manager,
                                       struct ContactPosition *position,
                                       struct ContactPosition *out)
{
    struct SolarRootEntry *entry = manager->entries;
    s32 bestDistance = 0x7FFFFFFF;
    struct ContactPosition *best = NULL;
    s32 i;
    for (i = 0; i < manager->count; i++) {
        struct ContactPosition *point = &entry->position;
        s32 x = position->x - point->x;
        s32 z = position->z - point->z;
        s32 distance = x * x + z * z;
        if (distance < bestDistance) {
            bestDistance = distance;
            best = point;
        }
        entry++;
    }
    if (best == NULL)
        return -1;
    if (out != NULL)
        *out = *best;
    return bestDistance;
}
