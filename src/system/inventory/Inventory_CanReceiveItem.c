#include "system/game_state/game_state.h"
// Checks whether an inventory category (items or key items or equipment or storage or fruit or unlocks) has room; core of Inventory_CanReceiveItemFromSc
s32 Inventory_IsKeyItemId(s32);
s32 Inventory_GetItemId(s32);
s32 Inventory_GetKeyItemId(s32);
s32 Inventory_GetEquipmentId(s32);
s32 SolarFruit_GetInventorySlot(s32);
s32 GameState_GetUnlockEntry(s32);
s32 Inventory_CanReceiveItem(u32 category, s32 item)
{
    s32 i;
    switch (category) {
        case 0:
            if (!Inventory_IsKeyItemId(item)) {
                for (i = 0; i <= 15; i++)
                    if (Inventory_GetItemId(i) < 0)
                        return 1;
            } else {
                for (i = 0; i <= 15; i++)
                    if (Inventory_GetKeyItemId(i) < 0)
                        return 1;
            }
            break;
        case 1:
            if (gGameState->form == 6)
                break;
            for (i = 0; i <= 15; i++)
                if (Inventory_GetEquipmentId(i) == 0xFF)
                    return 1;
            break;
        case 2:
            if (gGameState->form == 6)
                break;
            for (i = 0; i <= 15; i++)
                if (gGameState->itemStorage.table160[i] < 0)
                    return 1;
            break;
        case 4:
            if (gGameState->form == 6)
                break;
            for (i = 0; i <= 7; i++)
                if (SolarFruit_GetInventorySlot(i) == -1)
                    return 1;
            break;
        case 5:
            if (gGameState->form == 6)
                break;
            for (i = 0; i <= 11; i++)
                if (GameState_GetUnlockEntry(i) == 0)
                    return 1;
            break;
        case 3:
        case 6:
            if (gGameState->form == 6)
                break;
            return 1;
    }
    return 0;
}
