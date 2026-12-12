#include "system/inventory/accessory.h"
u32 Inventory_GetAccessoryObtainedFlag(u32);
u32 GameState_CountCollectedAccessoryTypes(void)
{
    u32 count = 0;
    s32 i;

    for (i = 0; i < ACCESSORY_COUNT; i++) {
        if (i != ACCESSORY_WHITE_GAUNTLET && i != ACCESSORY_FORTE_MANTLE &&
            i != ACCESSORY_SWEATY_GLOVES && i != ACCESSORY_UNDEAD_FINGERNAIL &&
            Inventory_GetAccessoryObtainedFlag(i))
            count++;
    }
    return count;
}
