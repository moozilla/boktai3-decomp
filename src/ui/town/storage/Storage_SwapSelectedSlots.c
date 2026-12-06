#include "global.h"
#include "ui/town/storage_screen.h"
// swaps the selected and saved slots by category kind (items equipment via Inventory_SwapEquipmentEntries consumables via MenuPanel_SwapConsumableSlots)
void Inventory_SwapConsumableSlots(u32, u32);
void Inventory_SwapEquipmentEntries(u32, u32);
void MenuPanel_SwapConsumableSlots(u32, u32);
void Storage_SwapSelectedSlots(struct StorageScreen *screen)
{
    switch (screen->categoryKinds[screen->category] >> 1) {
        case 0:
            Inventory_SwapConsumableSlots(screen->slots[screen->selection],
                                          screen->slots[screen->savedSelection]);
            break;
        case 1:
            Inventory_SwapEquipmentEntries(screen->slots[screen->selection],
                                           screen->slots[screen->savedSelection]);
            break;
        case 2:
            MenuPanel_SwapConsumableSlots(screen->slots[screen->selection],
                                          screen->slots[screen->savedSelection]);
            break;
    }
}
