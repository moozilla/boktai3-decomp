#include "engine/video/palette_resource.h"
#include "engine/video/bg_visibility.h"
#include "objects/pile_driver/pile_driver.h"
void PileDriver_InitOverlay(struct PileDriver *panel)
{
    struct OverlayResource {
        u32 words[3];
        u8 *pointers[3];
    } resource, *original = ScriptProc_Start(0xC091, 0xAD57);
    s32 i;
    struct PaletteResource *palette;
    panel->overlayMap = original;
    resource = *original;
    resource.pointers[0] += (u32)original;
    resource.pointers[1] += (u32)original;
    resource.pointers[2] += (u32)original;
    Bg_ShowLayer(BG_LAYER_3);
    Bg_SetPriority(3, 1);
    palette = ScriptProc_Start(0x92B3, 0xE2BA);
    panel->overlayPalette = palette->banks[8];
    for (i = 0; i < 4; i++) {
        panel->currentLevels[i] = 5;
        panel->targetLevels[i] = 5;
    }
}
