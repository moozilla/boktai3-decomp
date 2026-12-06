#include "global.h"
#include "ui/town/storage_screen.h"
void Storage_SwapSelectedSlots(struct StorageScreen *);
void Storage_BeginCategoryBrowse(struct StorageScreen *);
void Storage_UpdateItemTransition(struct StorageScreen *screen)
{
    if (SceneInput_TickPairTransition(&screen->markers)) {
        Storage_SwapSelectedSlots(screen);
        Storage_BeginCategoryBrowse(screen);
    }
}
