#include "gba/defines.h"
#include "gba/io_reg.h"
#include "engine/video/palette_resource.h"
#include "gba/syscall.h"
#include "objects/pile_driver/pile_driver.h"
void PileDriver_InitBackground(struct PileDriver *panel)
{
    void *map = ScriptProc_Start(0xC091, gPileDriverBackgroundResources[panel->resourceIndex]);
    s32 id;
    struct PaletteResource *resource;
    panel->backgroundMap = map;
    id = 0;
    Bg_SetupLayers(3, 0, map, 0, 0, 1, &id);
    Bg_SetLayerMap(1, panel->backgroundMap, 0);
    {
        u16 *control = &gDispCntShadow;
        s32 mask = ~DISPCNT_BG1_ON;
        *control &= mask;
    }
    Bg_SetPriority(1, 0);
    REG_BLDCNT = 0x3C42;
    REG_BLDALPHA = BLDALPHA_BLEND(0x10, 8);
    REG_BLDY = 0;
    resource = ScriptProc_Start(0x92B3, 0xF308);
    panel->palette = resource->banks[12];
    CpuCopy32(panel->palette, gBgPaletteBank12, 32);
}
