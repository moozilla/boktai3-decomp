#include "global.h"
#include "engine/ram.h"
#include "objects/wooden_crate/wooden_crate.h"

struct WoodenCrate *WoodenCrate_FindByName(u32 name)
{
    struct WoodenCrateManager *manager = (struct WoodenCrateManager *)gWoodenCrateManager;
    s32 i;
    struct WoodenCrate *crate;

    if (!manager)
        return 0;
    for (i = 0; i < 12; i++) {
        if (WoodenCrateManager_IsSlotUsed(manager, i)) {
            crate = &manager->slots[i];
            if (crate->name == name)
                return crate;
        }
    }
    return 0;
}
