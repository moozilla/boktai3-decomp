#include "global.h"
#include "ui/town/storage_screen.h"
void Storage_BeginItemSpecialMove(struct StorageScreen *);
void Storage_BeginEquipmentSpecialMove(struct StorageScreen *);
void Storage_BeginConsumableSpecialMove(struct StorageScreen *);
void Storage_BeginSelectedItemTransition(struct StorageScreen *screen)
{
    switch (screen->categoryKinds[screen->category] >> 1) {
        case 0:
            Storage_BeginItemSpecialMove(screen);
            break;
        case 1:
            Storage_BeginEquipmentSpecialMove(screen);
            break;
        case 2:
            Storage_BeginConsumableSpecialMove(screen);
            break;
    }
}
