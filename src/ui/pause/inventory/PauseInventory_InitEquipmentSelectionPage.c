#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseMenu_CloseTextWindows(void *);
void Hud_SetupBackgroundLayer(void *, u32, int, int, u32);
void PauseMenu_HideAllSprites(void *);
void PauseMenu_LoadSpriteKeyframe(void *, int, int);
void PauseMenu_ClearSpriteFlags(void *, int, int);
void PauseMenu_ShowPromptSprite(void *, int, int);
void PauseInventory_EnterEquipmentSelection(void *);
void Hud_DrawHeaderCounter(void);
void PauseMenu_LayoutCategoryWidgets(void *);
void SceneHud_RefreshEquippedActionIcons(void *);
void PauseMenu_SetPromptIconPositions(void *, int, int);
void MenuDisplay_UpdateActionPrompt(void *, int);
void SceneHud_UpdateSecondaryActionSelection(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void ScrollingDialogue_HideImmediately(void);
void MenuDisplay_SnapshotValues(void *);
void InventoryPanel_UpdateSelectedUnlock(void *, int, int, int, int);
void PauseInventory_InitEquipmentSelectionPage(struct SceneHudState *p)
{
    PauseMenu_CloseTextWindows(p);
    Hud_SetupBackgroundLayer(p, p->panelResource, 0, 7, p->panelConfig);
    PauseMenu_HideAllSprites(p);
    PauseMenu_LoadSpriteKeyframe(p, 0, 0x54);
    PauseMenu_ClearSpriteFlags(p, 0x4d, 1);
    PauseMenu_ShowPromptSprite(p, 8, 0x20);
    PauseMenu_LoadSpriteKeyframe(p, 8, 0x71);
    PauseInventory_EnterEquipmentSelection(p);
    Hud_DrawHeaderCounter();
    PauseMenu_LayoutCategoryWidgets(p);
    SceneHud_RefreshEquippedActionIcons(p);
    PauseMenu_SetPromptIconPositions(p, 0, 0);
    {
        u32 v = p->actionCursor;
        int b = 1;
        if (v <= 7)
            b = 0;
        MenuDisplay_UpdateActionPrompt(p, b);
    }
    Hud_SetInteractionCallback(p, SceneHud_UpdateSecondaryActionSelection, 0);
    MenuDisplay_SetPaletteOverrides(p, 0, 1, 0, 0);
    ScrollingDialogue_HideImmediately();
    MenuDisplay_SnapshotValues(p);
    InventoryPanel_UpdateSelectedUnlock(p, 3, 14, 0, 0);
}
