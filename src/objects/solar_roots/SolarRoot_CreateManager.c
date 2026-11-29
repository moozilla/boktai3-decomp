#include "objects/solar_roots/solar_root.h"
#include "engine/ram.h"

struct SolarRootManager *SolarRoot_CreateManager(void)
{
    struct SolarRootManager *manager = Task_Create(8, sizeof(*manager));
    if (manager != 0) {
        Task_SetCallbacks(manager, (void (*)(void *))SolarRoot_UpdateManager,
                          (void (*)(void *))GrowthManager_Destroy);
        if (SolarRoot_InitManager(manager) < 0) {
            Task_Kill(manager);
            return 0;
        }
    }
    gGrowthHazardManager = (u32)manager;
    return manager;
}
