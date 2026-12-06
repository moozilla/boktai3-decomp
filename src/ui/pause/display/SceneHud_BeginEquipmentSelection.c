#include "global.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_RefreshEquipmentIcons(void *, int);
void Hud_RestoreSecondaryGridSelection(void *);
void PauseInventory_InitializeActionCells(void *, int);
void PauseMenu_ClearSpriteFlags(void *, int, int);
void PauseMenu_AddSpriteFlags(void *, int, int);
void InventoryPanel_ShowStatusIcons(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
void MenuDisplay_DrawStatComparison(void *, int, int);
void PauseMenu_RefreshEquipmentPanel(void *);
void Hud_UpdateInventoryMenuInput(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void InventoryPanel_UpdateSelectedUnlock(void *, int, int, int, int);
void InventoryPanel_UpdateSelectedEquipment(void *, int, int, int, int);
void SceneHud_HideEquipmentDescription(void *);
void SceneHud_BeginEquipmentSelection(struct SceneHudState *p)
{
    SceneHud_RefreshEquipmentIcons(p, 0);
    Hud_RestoreSecondaryGridSelection(p->actionInput);
    PauseInventory_InitializeActionCells(p->actionInput, 0xe1);
    PauseMenu_ClearSpriteFlags(p, 4, 1);
    PauseMenu_AddSpriteFlags(p, 6, 1);
    PauseMenu_AddSpriteFlags(p, 5, 1);
    InventoryPanel_ShowStatusIcons(p);
    MenuDisplay_UpdateActionPrompt(p, 2);
    MenuDisplay_DrawStatComparison(p, 10, 6);
    PauseMenu_RefreshEquipmentPanel(p);
    Hud_SetInteractionCallback(p, Hud_UpdateInventoryMenuInput, 0);
    MenuDisplay_SetPaletteOverrides(p, 0, 1, 0, 0);
    InventoryPanel_UpdateSelectedUnlock(p, 8, 3, 0, 0);
    InventoryPanel_UpdateSelectedEquipment(p, 8, 4, 0, 0);
    SceneHud_HideEquipmentDescription(p);
}
