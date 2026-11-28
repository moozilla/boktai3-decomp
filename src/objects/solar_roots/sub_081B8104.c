#include "objects/solar_roots/solar_root.h"
#include "engine/ram.h"

u8 sub_081B8104(void)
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
