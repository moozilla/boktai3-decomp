#include "objects/solar_roots/solar_root.h"
#include "scene/collision/contact_collider.h"

void SolarRoot_UpdateIdle(struct SolarRootEntry *entry)
{
    ContactCollider_ClearFlags(&entry->collider, 4);
    if (entry->hitCount >= entry->hitsRequired)
        AnimatedMarker_BeginActive(entry);
}
