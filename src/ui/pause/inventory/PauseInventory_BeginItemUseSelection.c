#include "global.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_RefreshEquipmentIcons(void *, int);
void SceneHud_TickEquipmentToggle(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void Inventory_InitializeSelectionGrid(void *, int, int);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void PauseMenu_ResetItemCursor(void *);
void SceneHud_GetActionIconPosition(void *, int);
void SceneHud_ShowEquipmentDetails(void *);
void InventoryPanel_DrawStatComparison(void *, int, int, int, int, int);
void MenuDisplay_UpdateActionPrompt(void *, int);
void PauseInventory_BeginItemUseSelection(struct SceneHudState *p, int flag)
{
    SceneHud_RefreshEquipmentIcons(p, 0);
    Hud_SetInteractionCallback(p, SceneHud_TickEquipmentToggle, 1);
    Inventory_InitializeSelectionGrid(p->actionInput, 1, 0);
    MenuDisplay_SetPaletteOverrides(p, 1, 0, 0, 0);
    if (flag)
        PauseMenu_ResetItemCursor(p);
    SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
    SceneHud_ShowEquipmentDetails(p);
    InventoryPanel_DrawStatComparison(p, 0, 1, 0, 0, 0);
    MenuDisplay_UpdateActionPrompt(p, 2);
}
