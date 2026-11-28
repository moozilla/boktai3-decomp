#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseInventory_InitializeActionCells(void *, int);
void Hud_SetGridPosition(void *, int, int);
void SceneHud_GetActionIconPosition(void *, int);
void PauseMenu_AddSpriteFlags(void *, int, int);
void PauseMenu_ClearSpriteFlags(void *, int, int);
void PauseInventory_InitItemCursors(struct SceneHudState *p)
{
    PauseInventory_InitializeActionCells(p->actionInput, 0xe1);
    Hud_SetGridPosition(p->actionInput, 8, 0);
    SceneHud_GetActionIconPosition(&p->categoryWidgets[4].position, p->actionCursor);
    PauseMenu_AddSpriteFlags(p, 5, 1);
    Anim_LoadKeyframe(&p->categoryWidgets[5], p->widgetResource, 0x4d, 0);
    PauseMenu_AddSpriteFlags(p, 6, 1);
    Anim_LoadKeyframe(&p->categoryWidgets[6], p->widgetResource, 0x4e, 0);
    PauseMenu_ClearSpriteFlags(p, 4, 1);
    SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
}
