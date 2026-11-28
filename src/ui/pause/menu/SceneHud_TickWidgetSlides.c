#include "global.h"
#include "ui/pause/scene_hud_display.h"

s32 PauseMenu_GetEquipmentRowY(struct SceneHudState *, s32, s32, s32, s32);

void SceneHud_TickWidgetSlides(struct SceneHudState *hud)
{
    s32 row;

    if (hud->primarySlideTimer) {
        hud->primarySlideTimer--;
        for (row = 0; row < 3; row++) {
            hud->primaryWidgets[row].position.y = PauseMenu_GetEquipmentRowY(
                hud, row, hud->primarySelection, 3, hud->primarySlideTimer);
        }
    }

    if (hud->secondarySlideTimer) {
        hud->secondarySlideTimer--;
        for (row = 0; row < 3; row++) {
            hud->secondaryWidgets[row].position.y =
                PauseMenu_GetEquipmentRowY(hud, row, hud->selection, 3, hud->secondarySlideTimer);
        }
    }

    if (hud->tertiarySlideTimer) {
        hud->tertiarySlideTimer--;
        for (row = 0; row < 3; row++) {
            hud->tertiaryWidgets[row].position.y = PauseMenu_GetEquipmentRowY(
                hud, row, hud->tertiarySelection, 3, hud->tertiarySlideTimer);
        }
    }
}
