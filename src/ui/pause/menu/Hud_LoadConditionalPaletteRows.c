#include "global.h"
#include "engine/video/palette_pulse.h"
#include "engine/video/render.h"
#include "ui/pause/scene_hud_display.h"

static const u16 sHudConditionalPalette[] = {0xD01B, 0xD000, 0xD000, 0xD41B, 0xD02B, 0xD000,
                                             0xD000, 0xD42B, 0xD02B, 0xD000, 0xD000, 0xD42B,
                                             0xD81B, 0xD000, 0xD000, 0xDC1B};
u16 *Hud_GetTilemapCell(s32, s32, s32);
s32 PauseMenu_IsEquipmentSelectionEnabled(struct SceneHudState *);

void Hud_LoadConditionalPaletteRows(struct SceneHudState *hud)
{
    const u16 *source = sHudConditionalPalette;
    s32 row, column;

    for (row = 0; row < 4; row++) {
        u16 *primary = Hud_GetTilemapCell(0, 0, row + 16);
        u16 *secondary = Hud_GetTilemapCell(0, 22, row + 16);
        u16 *tertiary = Hud_GetTilemapCell(0, 26, row + 16);
        for (column = 0; column < 4; column++) {
            if (hud->primaryVisible)
                *primary++ = *source;
            if (!PauseMenu_IsEquipmentSelectionEnabled(hud)) {
                *secondary++ = *source;
                *tertiary++ = *source;
            }
            source++;
        }
    }
    hud->unknown13F0 = 0;
    Palette_UpdateHighlightPulse(gBgPaletteBank13Color2, &hud->unknown13F0);
}
