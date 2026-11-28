#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseMenu_AddSpriteFlags(void *, int, int);
void PauseMenu_ClearSpriteFlags(void *, s32, u32);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void Hud_SetGridPosition(void *, int, int);
void Inventory_InitializeSelectionGrid(void *, int, int);
void SceneHud_GetActionIconPosition(void *, int);
void SceneHud_InitializeActionInput(struct SceneHudState *s)
{
    if (s->actionCategory == 0)
        Inventory_InitializeSelectionGrid(s->actionInput, 1, 0xe1);
    else
        Inventory_InitializeSelectionGrid(s->actionInput, 1, 0x61);
    Hud_SetGridPosition(s->actionInput, 8, 0);
    SceneHud_GetActionIconPosition(&s->categoryWidgets[4].position, s->actionCursor);
    PauseMenu_AddSpriteFlags(s, 5, 1);
    Anim_LoadKeyframe(&s->categoryWidgets[5], s->widgetResource, 0x4d, 0);
    PauseMenu_AddSpriteFlags(s, 6, 1);
    Anim_LoadKeyframe(&s->categoryWidgets[6], s->widgetResource, 0x4e, 0);
    PauseMenu_ClearSpriteFlags(s, 4, 1);
    SceneHud_GetActionIconPosition(&s->categoryWidgets[5].position, s->actionCursor);
    MenuDisplay_SetPaletteOverrides(s, 0, 1, 0, 0);
}
