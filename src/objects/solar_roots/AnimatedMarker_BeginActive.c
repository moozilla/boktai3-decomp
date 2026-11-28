#include "objects/solar_roots/solar_root.h"

static inline void SolarRoot_SetUpdate(struct SolarRootEntry *entry,
                                       void (*update)(struct SolarRootEntry *), u8 state)
{
    entry->update = update;
    entry->stateTimer = 0;
    entry->state = state;
}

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
    SolarRoot_SetUpdate(entry, AnimatedMarker_TickActive, SOLAR_ROOT_STATE_REVEALED);
}
