#include "engine/video/palette_resource.h"
#include "gba/syscall.h"
#include "objects/pile_driver/pile_driver.h"
void PileDriver_LoadModePalette(struct PileDriver *panel)
{
    struct PaletteResource *resource = ScriptProc_Start(0x92B3, 0x313A);
    u16(*banks)[16] = resource->banks;
    CpuCopy32(banks[PileDriver_GetPaletteOffset(panel)], gBgPaletteBuffer, 64);
}
