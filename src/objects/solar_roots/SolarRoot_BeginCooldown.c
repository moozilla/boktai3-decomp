#include "objects/solar_roots/solar_root.h"

void SolarRoot_BeginCooldown(struct SolarRootEntry *entry)
{
    SolarRoot_SetFrame(&entry->sprite, 2);
    entry->health = entry->maxHealth;
    SolarRoot_SetUpdate(entry, SolarRoot_UpdateCooldown);
    SolarRoot_SetState(entry, SOLAR_ROOT_STATE_ACTIVE);
}
