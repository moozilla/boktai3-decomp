#include "global.h"
#include "ui/pause/scene_hud_display.h"
int PauseMenu_UpdateBinaryChoice(void *);
void SceneHud_RefreshActionIcons(void *);
void SceneHud_UpdateActionSelection(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void Inventory_InitializeSelectionGrid(void *, int, int);
void SceneHud_GetActionIconPosition(void *, int);
void SceneHud_ShowActionPreview(void *);
void Hud_SaveGridSelection(void *);
void InventoryPanel_ShowStatusIcons(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
void InventoryPanel_DrawStatComparison(void *, int, int, int, int, int);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void MessageWindow_Clear(void);
void SceneHud_DispatchSelectedAction(void *);
void PauseMenu_OnItemUseConfirmationUpdate(struct SceneHudState *p)
{
    int r = PauseMenu_UpdateBinaryChoice(p);
    if (r == 0) {
        Sound_PlaySong(0xde);
        SceneHud_RefreshActionIcons(p);
        Hud_SetInteractionCallback(p, SceneHud_UpdateActionSelection, 1);
        Inventory_InitializeSelectionGrid(p->actionInput, 1, 0);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        SceneHud_ShowActionPreview(p);
        Hud_SaveGridSelection(p->actionInput);
        InventoryPanel_ShowStatusIcons(p);
        MenuDisplay_UpdateActionPrompt(p, 4);
        InventoryPanel_DrawStatComparison(p, 0, 0, 0, 1, r);
        MenuDisplay_SetPaletteOverrides(p, 1, 0, 0, r);
    } else if (r == 1) {
        MessageWindow_Clear();
        SceneHud_DispatchSelectedAction(p);
    }
}
