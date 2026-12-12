#include "system/inventory/accessory.h"
#include "global.h"
s32 Inventory_GetAccessoryId(u32);
void PauseInventory_AccumulateAccessoryEffects(u32 slot, u16 *bonuses)
{
    const struct AccessoryDefinition *item;
    s32 i;
    if (Inventory_GetAccessoryId(slot) != -1) {
        item = GameState_GetAccessoryDefinition(Inventory_GetAccessoryId(slot));
        for (i = 0; i < 2; i++) {
            u32 kind, amount;
            if (i == 0) {
                kind = item->effects[0].kind;
                amount = item->effects[0].amount;
            } else {
                kind = item->effects[1].kind;
                amount = item->effects[1].amount;
            }
            switch (kind) {
                case 1:
                    bonuses[1] += amount;
                    break;
                case 2:
                    bonuses[2] += amount;
                    break;
                case 3:
                    bonuses[2] += amount;
                    /* fall through */
                case 4:
                case 5:
                case 6:
                    bonuses[0] += amount;
                    break;
            }
        }
    }
}
