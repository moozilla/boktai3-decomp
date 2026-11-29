#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseMenu_SetSpritePalette(struct AnimSprite *, u16);
void SceneHud_InitActionIcons(struct SceneHudState *hud)
{
    struct SceneInputPackedPosition pos;
    pos.x = 8;
    pos.y = 0x88;
    pos.z = 0;
    AnimSprite_InitLinked(&hud->primaryWidgets[0], &hud->motionResource, 0xB6, 0x10, 0, 0, 0x3C,
                          &pos);
    PauseMenu_SetSpritePalette(&hud->primaryWidgets[0], 1);
    pos.x = 0xD8;
    pos.y = 0x88;
    pos.z = 0;
    AnimSprite_InitLinked(&hud->secondaryWidgets[0], &hud->motionResource, 0, 0x10, 0, 0, 0x3C,
                          &pos);
}
