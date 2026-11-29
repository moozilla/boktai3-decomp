#include "objects/solar_roots/solar_root.h"

void AnimatedMarker_BeginActive(struct SolarRootEntry *entry)
{
    entry->state = SOLAR_ROOT_STATE_REVEALED;
    TerrainModifiers_UnregisterCell(entry->cellOverride);
    AnimatedMarker_RegisterOccupiedCell(entry);
    {
        struct ContactCollider *collider = &entry->collider;
        collider->contactFlags = 32;
        collider->flags |= 4;
    }
    SolarRoot_SetUpdate(entry, AnimatedMarker_TickActive);
    SolarRoot_SetState(entry, SOLAR_ROOT_STATE_REVEALED);
}
