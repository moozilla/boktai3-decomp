#include "global.h"
#include "objects/wooden_crate/wooden_crate.h"

void Memory_Clear(void *, u32);

struct WoodenCrate *WoodenCrate_AllocateSlot(struct WoodenCrateManager *manager)
{
    s32 i;
    struct WoodenCrate *crate;
    for (i = 0; i < 12; i++) {
        if (!WoodenCrateManager_IsSlotUsed(manager, i)) {
            crate = &manager->slots[i];
            manager->used |= 1 << i;
            Memory_Clear(crate, sizeof(*crate));
            crate->index = i;
            return crate;
        }
    }
    return 0;
}
