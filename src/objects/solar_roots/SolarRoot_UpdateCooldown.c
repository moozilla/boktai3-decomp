#include "objects/solar_roots/solar_root.h"

void SolarRoot_UpdateCooldown(struct SolarRootEntry *entry)
{
    ContactCollider_ClearFlags(&entry->collider, 4);
    if (entry->flashTimer == 0 && entry->health <= 0)
        AnimatedMarker_BeginStateThree(entry);
}
