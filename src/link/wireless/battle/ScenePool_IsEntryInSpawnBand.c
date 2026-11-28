#include "global.h"
#include "link/wireless/scene_pool.h"

u32 ScenePool_IsEntryInSpawnBand(struct ScenePoolManager *manager, s32 i,
                                 struct ScenePoolEntry *entry)
{
    u32 bound;
    switch (entry->side) {
        case 0:
            bound = manager->leftBounds[i];
            if (bound > 0x18FFFF) {
                if (entry->origin <= bound - 0x64000 && entry->origin >= bound - 0xC8000)
                    return 1;
            }
            break;
        case 1:
            bound = manager->rightBounds[i];
            if (entry->origin >= bound + 0x64000 && entry->origin <= bound + 0xC8000)
                return 1;
            break;
    }
    return 0;
}
