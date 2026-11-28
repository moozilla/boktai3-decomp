#include "objects/pile_driver/pile_driver.h"
#include "gba/syscall.h"
void PileDriver_CycleOverlayPalette(struct PileDriver *panel)
{
    if (++panel->overlayFrame & 1) {
        u32 bank = (panel->overlayFrame >> 1) & 3;
        CpuCopy32((u16 *)panel->overlayPalette + bank * 16, &gBgPaletteBuffer[11 * 16], 32);
    }
}
