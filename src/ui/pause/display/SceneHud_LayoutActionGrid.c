#include "global.h"
#include "ui/pause/scene_hud_display.h"

void PauseMenu_SetSpritePalette(struct AnimSprite *, u16);
void SceneHud_RefreshActionIcons(struct SceneHudState *);

void SceneHud_LayoutActionGrid(struct SceneHudState *hud)
{
    struct ContactPosition origin;
    struct ContactPosition *gridOrigin = &origin;
    s32 i;

    gridOrigin->y = 32;
    ContactPosition_Set(gridOrigin, 112, gridOrigin->y, 0);
    gridOrigin->pad = 0;
    for (i = 0; i < 16; i++) {
        hud->categoryWidgets[i + 10].position = origin;
        hud->categoryWidgets[i + 10].position.x += (i & 3) * 24;
        hud->categoryWidgets[i + 10].position.y += (i >> 2) * 24;
    }
    SceneHud_RefreshActionIcons(hud);
    AnimSprite_Show(&hud->actionPanelWidgets[0]);
    AnimSprite_Show(&hud->actionPanelWidgets[1]);
    if (hud->actionCategory == 0) {
        AnimSprite_Show(&hud->actionPanelWidgets[3]);
        PauseMenu_SetSpritePalette(&hud->actionPanelWidgets[3], 0x373);
    }
    AnimSprite_Show(&hud->actionPanelWidgets[2]);
    if (hud->actionInput[0] & 0x40)
        PauseMenu_SetSpritePalette(&hud->actionPanelWidgets[2], 0x373);
    else
        PauseMenu_SetSpritePalette(&hud->actionPanelWidgets[2], 0x374);
}
