#include "global.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_RefreshEquipmentIcons(void *, int);
void PauseInventory_UpdateItemDiscardSelection(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void PauseMenu_ClearSpriteFlags(void *, int, int);
void PauseMenu_ResetItemCursor(void *);
void Inventory_InitializeSelectionGrid(void *, int, int);
void MenuDisplay_UpdateActionPrompt(void *, int);
void SceneHud_ShowEquipmentDetails(void *);
void PauseInventory_BeginItemDiscardSelection(struct SceneHudState *p, int flag)
{
    SceneHud_RefreshEquipmentIcons(p, 1);
    Hud_SetInteractionCallback(p, PauseInventory_UpdateItemDiscardSelection, 1);
    MenuDisplay_SetPaletteOverrides(p, 1, 0, 0, 0);
    PauseMenu_ClearSpriteFlags(p, 5, 1);
    if (flag)
        PauseMenu_ResetItemCursor(p);
    Inventory_InitializeSelectionGrid(p->actionInput, 1, 0);
    MenuDisplay_UpdateActionPrompt(p, 2);
    SceneHud_ShowEquipmentDetails(p);
}
