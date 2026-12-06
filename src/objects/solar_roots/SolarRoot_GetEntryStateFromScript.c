#include "objects/solar_roots/solar_root.h"
#include "engine/ram.h"
// reads script keyword i and returns the state of the growth manager entry with that script id (0 if none)

u8 SolarRoot_GetEntryStateFromScript(void)
{
    struct SolarRootManager *manager = (struct SolarRootManager *)gGrowthHazardManager;
    if (manager != NULL) {
        s32 id;
        s32 i;
        if (Script_SeekToKeyword('i'))
            id = Script_GetValue();
        else
            id = 0;
        for (i = 0; i < manager->count; i++) {
            if (manager->entries[i].scriptId == id)
                return manager->entries[i].state;
        }
    }
    return 0;
}
