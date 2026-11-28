#include "global.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_ConfigureActionGrid(u8 *, u32, u32);
void Hud_SetGridPosition(u8 *, u32, u32);
void SceneHud_SetActionCursorPosition(u8 *, u32);
void PauseMenu_RefreshFruitAndUnlockIcons(u8 *);
void PauseMenu_AddSpriteFlags(u8 *, u32, u32);
void PauseMenu_ClearSpriteFlags(u8 *, u32, u32);
void PauseInventory_EnterEquipmentSelection(struct SceneHudState *s)
{
    SceneHud_ConfigureActionGrid(s->actionInput, 0x61, 0);
    Hud_SetGridPosition(s->actionInput, 8, 0);
    SceneHud_SetActionCursorPosition(&s->categoryWidgets[4].position, s->actionCursor);
    PauseMenu_RefreshFruitAndUnlockIcons(s);
    PauseMenu_AddSpriteFlags(s, 5, 1);
    Anim_LoadKeyframe(&s->categoryWidgets[5], s->widgetResource, 0x4D, 0);
    PauseMenu_AddSpriteFlags(s, 6, 1);
    Anim_LoadKeyframe(&s->categoryWidgets[6], s->widgetResource, 0x4E, 0);
    PauseMenu_ClearSpriteFlags(s, 4, 1);
}
