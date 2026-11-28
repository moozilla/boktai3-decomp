#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseMenu_RefreshFruitAndUnlockIcons(u8 *);
void Hud_RestoreSecondaryGridSelection(void *);
void SceneHud_ConfigureActionGrid(void *, u32, u32);
void PauseMenu_ClearSpriteFlags(u8 *, u32, u32);
void PauseMenu_AddSpriteFlags(u8 *, u32, u32);
void SceneHud_SetActionCursorPosition(void *, u32);
void MenuDisplay_UpdateActionPrompt(u8 *, u32);
void PauseMenu_RefreshEquipmentPanel(u8 *);
void SelectionPanel_ResetSecondarySelection(u8 *);
void PauseMenu_SetPromptIconPositions(u8 *, u32, u32);
void Hud_SetInteractionCallback(u8 *, void *, u32);
void SceneHud_UpdateSecondaryActionSelection(void);
void MenuDisplay_SetPaletteOverrides(u8 *, u32, u32, u32, u32);
u32 InventoryPanel_UpdateSelectedUnlock(u8 *, u32, u32, u32, u32);
void InventoryPanel_SetEntryRow(u8 *, u32, u32, u32, u32, u32);
void SceneHud_RefreshEquippedActionIcons(u8 *);
void PauseInventory_ReturnToEquipmentSelection(struct SceneHudState *s)
{
    u32 result;
    PauseMenu_RefreshFruitAndUnlockIcons(s);
    Hud_RestoreSecondaryGridSelection(s->actionInput);
    SceneHud_ConfigureActionGrid(s->actionInput, 0x61, 0);
    PauseMenu_ClearSpriteFlags(s, 4, 1);
    PauseMenu_AddSpriteFlags(s, 6, 1);
    PauseMenu_AddSpriteFlags(s, 5, 1);
    SceneHud_SetActionCursorPosition(&s->categoryWidgets[4].position, s->actionCursor);
    {
        u8 v = s->actionCursor;
        u32 r = 1;
        if (v <= 7)
            r = 0;
        MenuDisplay_UpdateActionPrompt(s, r);
    }
    PauseMenu_RefreshEquipmentPanel(s);
    SelectionPanel_ResetSecondarySelection(s);
    PauseMenu_SetPromptIconPositions(s, 0, 0);
    Hud_SetInteractionCallback(s, SceneHud_UpdateSecondaryActionSelection, 0);
    {
        struct SceneHudControlAnimation *animation = &s->actionAnimation;
        animation->flags |= 1;
    }
    MessageWindow_Clear();
    ScrollingDialogue_RequestHide();
    MenuDisplay_SetPaletteOverrides(s, 0, 1, 0, 0);
    result = InventoryPanel_UpdateSelectedUnlock(s, 0, 0, 1, 0);
    InventoryPanel_SetEntryRow(s, 3, 14, result, 0, 0x47);
    SceneHud_RefreshEquippedActionIcons(s);
}
