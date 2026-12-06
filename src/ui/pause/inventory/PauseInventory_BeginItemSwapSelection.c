#include "global.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_RefreshEquipmentIcons(void *, int);
void PauseInventory_UpdateItemSwapSelection(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void Hud_SetGridPosition(void *, int, int);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void PauseMenu_AddSpriteFlags(void *, int, int);
void Inventory_InitializeSelectionGrid(void *, int, int);
void MenuDisplay_UpdateActionPrompt(void *, int);
void SceneHud_ShowEquipmentDetails(void *);
void PauseInventory_BeginItemSwapSelection(struct SceneHudState *p, int flag)
{
    SceneHud_RefreshEquipmentIcons(p, 0);
    Hud_SetInteractionCallback(p, PauseInventory_UpdateItemSwapSelection, 1);
    if (flag)
        Hud_SetGridPosition(p->actionInput, 0, 0);
    MenuDisplay_SetPaletteOverrides(p, 1, 0, 0, 0);
    PauseMenu_AddSpriteFlags(p, 6, 1);
    Inventory_InitializeSelectionGrid(p->actionInput, 1, 0);
    MenuDisplay_UpdateActionPrompt(p, 2);
    SceneHud_ShowEquipmentDetails(p);
}
