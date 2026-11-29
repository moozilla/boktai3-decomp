#include "objects/solar_roots/solar_root.h"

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
    SolarRoot_SetUpdate(entry, SolarRoot_UpdateIdle);
    SolarRoot_SetState(entry, SOLAR_ROOT_STATE_IDLE);
}
