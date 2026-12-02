#include "ui/town/scene_consumable_definition.h"
u32 Inventory_GetConsumableObtainedFlag(u32);
u32 GameState_CountCollectedConsumableTypes(void)
{
    u32 count = 0;
    s32 i;

    for (i = 0; i < 48; i++) {
        if (i != CONSUMABLE_TAROT_EMPRESS && i != CONSUMABLE_WARP_LEAF &&
            i != CONSUMABLE_TAROT_WHEEL_OF_FORTUNE && i != CONSUMABLE_TAROT_MOON &&
            Inventory_GetConsumableObtainedFlag(i))
            count++;
    }
    return count;
}
