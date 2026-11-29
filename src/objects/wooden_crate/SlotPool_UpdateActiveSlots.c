#include "global.h"
#include "objects/wooden_crate/wooden_crate.h"

extern void *gUnk_0860649C[];

static inline void WoodenCrate_Dispatch(struct WoodenCrateManager *manager,
                                        struct WoodenCrate *slot)
{
    sub_08249240(manager, slot, gUnk_0860649C[slot->state]);
}
s32 SlotPool_UpdateActiveSlots(struct WoodenCrateManager *manager)
{
    struct WoodenCrate *slots = manager->slots;
    s32 i;

    if (!manager->used)
        return 0;
    for (i = 0; i < 12; i++) {
        if (WoodenCrateManager_IsSlotUsed(manager, i))
            WoodenCrate_Dispatch(manager, &slots[i]);
    }
    return 0;
}
