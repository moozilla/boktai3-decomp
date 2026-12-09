#include "objects/solar_roots/solar_root.h"
extern u32 gSolarRootFlashPalettes[];

s32 SolarRoot_UpdateManager(struct SolarRootManager *manager)
{
    s32 i;
    SolarRoot_UpdateSharedFlash(manager);
    if (manager->source->power > 0) {
        for (i = 0; i < manager->count; i++) {
            struct SolarRootEntry *entry = &manager->entries[i];
            Callback_InvokeActor(entry, entry->update);
            if (entry->flashTimer != 0) {
                entry->flashTimer--;
                if (entry->flashTimer != 0) {
                    entry->animation.paletteIndex = gSolarRootFlashPalettes[entry->flashIndex];
                    entry->animation.palette = manager->palettes[entry->flashIndex];
                } else {
                    AnimData_SelectPaletteBank(&entry->animation, 0xd5);
                }
            }
        }
    }
    return 0;
}
