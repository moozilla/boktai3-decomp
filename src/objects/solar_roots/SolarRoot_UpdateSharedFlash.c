#include "objects/solar_roots/solar_root.h"
#include "engine/video/render.h"
#include "gba/macro.h"
#include "gba/syscall.h"

extern const u32 gSolarRootFlashPalettes[];

// Starts 32-tick palette flashes and blends their last 15 ticks.
void SolarRoot_UpdateSharedFlash(struct SolarRootManager *manager)
{
    s32 i;

    if (manager->pendingFlashes) {
        if (manager->pendingFlashes & 1) {
            Sound_PlaySong(0x1A9);
            manager->flashTimers[0] = 32;
        }
        if (manager->pendingFlashes & 2) {
            Sound_PlaySong(0x13E);
            manager->flashTimers[1] = 32;
        }
        manager->pendingFlashes = 0;
    }
    for (i = 0; i < 2; i++) {
        if (manager->flashTimers[i]) {
            manager->flashTimers[i]--;
            if (manager->flashTimers[i] == 0) {
                CpuCopy32(gPaletteBankData + 0x1AA0, manager->palettes[i],
                          sizeof(manager->palettes[i]));
            } else if (manager->flashTimers[i] > 15) {
                CpuCopy32(gPaletteBankData + gSolarRootFlashPalettes[i] * 32, manager->palettes[i],
                          sizeof(manager->palettes[i]));
            } else {
                s32 weight = manager->flashTimers[i];
                s32 inverse = 16 - weight;
                const u16 *from = (const u16 *)(gPaletteBankData + gSolarRootFlashPalettes[i] * 32);
                const u16 *to = (const u16 *)(gPaletteBankData + 0x1AA0);
                s32 color;

                for (color = 0; color < 16; color++) {
                    s32 fromRed = *from & 31;
                    s32 fromGreen = (*from >> 5) & 31;
                    s32 fromBlue = (*from >> 10) & 31;
                    s32 toRed = *to & 31;
                    s32 toGreen = (*to >> 5) & 31;
                    s32 toBlue = (*to >> 10) & 31;
                    s32 red = (fromRed * weight + toRed * inverse) >> 4;
                    s32 green = (fromGreen * weight + toGreen * inverse) >> 4;
                    s32 blue = (fromBlue * weight + toBlue * inverse) >> 4;

                    manager->palettes[i][color] = (blue << 10) | (green << 5) | red;
                    from++;
                    to++;
                }
            }
        }
    }
}
