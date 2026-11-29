#include "objects/solar_roots/solar_root.h"
#include "engine/ram.h"

void SceneBody_Unregister(void *);

// confidence=low: HitSwitch_DestroyManager for the growth hazard's entries (0x118 bytes each,
// the cell always registered).
s32 GrowthManager_Destroy(struct SolarRootManager *manager)
{
    s32 i;
    for (i = 0; i < manager->count; i++) {
        struct SolarRootEntry *entry = &manager->entries[i];
        if (entry->bodyEnabled)
            SceneBody_Unregister(entry->body);
        Sprite_Remove(&entry->sprite);
        Collider_Remove(&entry->collider);
        TerrainModifiers_UnregisterCell(entry->cellOverride);
    }
    gGrowthHazardManager = 0;
    return 0;
}
