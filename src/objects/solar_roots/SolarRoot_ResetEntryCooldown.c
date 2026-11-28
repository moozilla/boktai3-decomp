#include "objects/solar_roots/solar_root.h"

void SolarRoot_ResetEntryCooldown(struct SolarRootManager *manager, s32 index)
{
    struct SolarRootEntry *entry = &manager->entries[index];
    if (entry->state == SOLAR_ROOT_STATE_ACTIVE) {
        entry->flashTimer = 0;
        entry->health = 0;
    }
}
