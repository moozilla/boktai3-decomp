#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
s32 Lens_GetInventorySlot(s32);
void SceneHud_RebuildTertiaryOptions(struct SceneHudState *p)
{
    s32 count = 0;
    s32 i;
    p->tertiarySelection = -1;
    for (i = 0; i < 8; i++) {
        if (*(gGameState->equippedLensSlots + i) >= 0) {
            s32 icon = Lens_GetInventorySlot(*(gGameState->equippedLensSlots + i));
            if (icon != -1) {
                if (i == gGameState->selectedLensSlot)
                    p->tertiarySelection = gGameState->selectedLensSlot;
                p->tertiaryOptions[count].icon = icon;
                p->tertiaryOptions[count].slot = i;
                count++;
            }
        }
    }
    if (p->tertiarySelection == -1) {
        p->tertiarySelection = 0;
        gGameState->selectedLensSlot = 0;
    }
    p->tertiaryVisible = count;
}
