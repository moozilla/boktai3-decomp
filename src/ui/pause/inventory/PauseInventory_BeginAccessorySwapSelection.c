#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseInventory_RefreshAccessoryIcons(void *);
void PauseInventory_UpdateAccessoryOptionSelection(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void Inventory_InitializeSelectionGrid(void *, int, int);
void Hud_SetGridPosition(void *, int, int);
void PauseMenu_AddSpriteFlags(void *, int, int);
void PauseInventory_RefreshAccessoryDescription(void *);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void MenuDisplay_UpdateActionPrompt(void *, int);
void PauseInventory_BeginAccessorySwapSelection(struct SceneHudState *p, int flag)
{
    PauseInventory_RefreshAccessoryIcons(p);
    Hud_SetInteractionCallback(p, PauseInventory_UpdateAccessoryOptionSelection, 1);
    Inventory_InitializeSelectionGrid(p->actionInput, 1, 0);
    if (flag)
        Hud_SetGridPosition(p->actionInput, 0, 0);
    PauseMenu_AddSpriteFlags(p, 6, 1);
    PauseInventory_RefreshAccessoryDescription(p);
    MenuDisplay_SetPaletteOverrides(p, 1, 0, 0, 0);
    MenuDisplay_UpdateActionPrompt(p, 3);
}
