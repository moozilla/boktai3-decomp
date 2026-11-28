#include "objects/solar_roots/solar_root.h"

static inline void SolarRoot_SetUpdate(struct SolarRootEntry *entry,
                                       void (*update)(struct SolarRootEntry *), u8 state)
{
    entry->update = update;
    entry->stateTimer = 0;
    entry->state = state;
}

void AnimatedMarker_BeginReveal(struct SolarRootEntry *entry)
{
    entry->sprite.flags &= ~0x200;
    entry->hitCount = 0;
    entry->state = SOLAR_ROOT_STATE_IDLE;
    entry->sprite.priority = 3;
    TerrainModifiers_UnregisterCell(entry->cellOverride);
    SolarRoot_RegisterCellEffect(entry);
    {
        struct ContactCollider *collider = &entry->collider;
        collider->contactFlags = 16;
    }
    entry->sprite.frame = 0;
    SolarRoot_SetUpdate(entry, SolarRoot_UpdateIdle, SOLAR_ROOT_STATE_IDLE);
}
