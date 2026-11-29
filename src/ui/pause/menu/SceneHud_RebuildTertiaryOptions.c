#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
s32 SolarFruit_GetInventorySlot(s32);
void SceneHud_RebuildTertiaryOptions(struct SceneHudState *p)
{
    s32 count = 0;
    s32 i;
    p->tertiarySelection = -1;
    for (i = 0; i < 8; i++) {
        if (*(gGameState->auxiliarySlots + i) >= 0) {
            s32 icon = SolarFruit_GetInventorySlot(*(gGameState->auxiliarySlots + i));
            if (icon != -1) {
                if (i == gGameState->actionAuxiliarySlot)
                    p->tertiarySelection = gGameState->actionAuxiliarySlot;
                p->tertiaryOptions[count].icon = icon;
                p->tertiaryOptions[count].slot = i;
                count++;
            }
        }
    }
    if (p->tertiarySelection == -1) {
        p->tertiarySelection = 0;
        gGameState->actionAuxiliarySlot = 0;
    }
    p->tertiaryVisible = count;
}
