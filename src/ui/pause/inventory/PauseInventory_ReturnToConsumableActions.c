#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseInventory_RefreshConsumableIcons(void *);
void Hud_RestoreSecondaryGridSelection(void *);
void SceneInput_BuildActionGrid(void *, int);
void PauseMenu_ClearSpriteFlags(void *, int, int);
void PauseMenu_AddSpriteFlags(void *, int, int);
void MenuDisplay_SnapshotValues(void *);
void MenuDisplay_DrawStatComparison(void *, int, int);
void InventoryPanel_UpdateSelectedUnlock(void *, int, int, int, int);
void InventoryPanel_UpdateSelectedEquipment(void *, int, int, int, int);
void InventoryPanel_ShowStatusIcons(void *);
void PauseInventory_UpdateConsumableActions(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void MessageWindow_Clear(void);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void PauseInventory_ClearDescription(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
void PauseInventory_ReturnToConsumableActions(struct SceneHudState *p)
{
    PauseInventory_RefreshConsumableIcons(p);
    Hud_RestoreSecondaryGridSelection(p->actionInput);
    SceneInput_BuildActionGrid(p->actionInput, 0xe1);
    PauseMenu_ClearSpriteFlags(p, 4, 1);
    PauseMenu_AddSpriteFlags(p, 6, 1);
    PauseMenu_AddSpriteFlags(p, 5, 1);
    MenuDisplay_SnapshotValues(p);
    MenuDisplay_DrawStatComparison(p, 10, 6);
    InventoryPanel_UpdateSelectedUnlock(p, 8, 3, 0, 0);
    InventoryPanel_UpdateSelectedEquipment(p, 8, 4, 0, 0);
    InventoryPanel_ShowStatusIcons(p);
    Hud_SetInteractionCallback(p, PauseInventory_UpdateConsumableActions, 0);
    MessageWindow_Clear();
    MenuDisplay_SetPaletteOverrides(p, 0, 1, 0, 0);
    PauseInventory_ClearDescription(p);
    MenuDisplay_UpdateActionPrompt(p, 3);
}
