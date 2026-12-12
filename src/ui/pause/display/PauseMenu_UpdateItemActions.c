#include "global.h"
#include "engine/input.h"
#include "ui/pause/scene_hud_display.h"

/* tentative: action-grid input handler for a pause-menu item screen */

void PauseMenu_ShowPromptSprite(void *, s32, s32);
void Hud_SaveSecondaryGridSelection(void *);
void SceneHud_GetActionIconPosition(void *, s32);
void MenuDisplay_UpdateActionPrompt(void *, s32);
void PauseMenu_SetPairedIcons(void *, s32, s32);
void PauseMenu_AddSpriteFlags(void *, s32, s32);
void PauseMenu_OpenPrompt(s32, s32, s32);
void PauseMenu_SetConfirmationIndicator(void *, s32);
void PauseMenu_HidePromptIcons(void *);
void Hud_SetInteractionCallback(void *, void (*)(struct SceneHudState *), s32);
void MenuDisplay_SetPaletteOverrides(void *, s32, s32, s32, s32);
void SceneHud_RefreshActionIcons(void *);
void Inventory_InitializeSelectionGrid(void *, s32, s32);
void PauseMenu_ResetItemCursor(void *);
void SceneHud_ShowActionPreview(void *);
void Hud_SaveGridSelection(void *);
void InventoryPanel_ShowStatusIcons(void *);
void InventoryPanel_DrawStatComparison(void *, s32, s32, s32, s32, s32);
void PauseMenu_ClearSpriteFlags(void *, s32, s32);
s32 SceneInput_NavigateGridKeys(void *, s32);
void PauseMenu_OnSortConfirmationUpdate(struct SceneHudState *);
void SceneHud_UpdateActionSelection(struct SceneHudState *);
void PauseMenu_OnSwapSelectionUpdate(struct SceneHudState *);
void PauseMenu_OnItemUseSelectionUpdate(struct SceneHudState *);
static inline void PauseMenu_BeginActionSelection(struct SceneHudState *p)
{
    SceneHud_RefreshActionIcons(p);
    Hud_SetInteractionCallback(p, SceneHud_UpdateActionSelection, 1);
    Inventory_InitializeSelectionGrid(p->actionInput, 1, 0);
    PauseMenu_ResetItemCursor(p);
    SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
    SceneHud_ShowActionPreview(p);
    Hud_SaveGridSelection(p->actionInput);
    InventoryPanel_ShowStatusIcons(p);
    MenuDisplay_UpdateActionPrompt(p, 4);
    InventoryPanel_DrawStatComparison(p, 0, 0, 0, 1, 0);
    MenuDisplay_SetPaletteOverrides(p, 1, 0, 0, 0);
}
static inline void PauseMenu_BeginSwapSelection(struct SceneHudState *p)
{
    SceneHud_RefreshActionIcons(p);
    Hud_SetInteractionCallback(p, PauseMenu_OnSwapSelectionUpdate, 1);
    Inventory_InitializeSelectionGrid(p->actionInput, 1, 0);
    PauseMenu_ResetItemCursor(p);
    SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
    SceneHud_ShowActionPreview(p);
    MenuDisplay_UpdateActionPrompt(p, 4);
    PauseMenu_AddSpriteFlags(p, 6, 1);
    MenuDisplay_SetPaletteOverrides(p, 1, 0, 0, 0);
}
static inline void PauseMenu_BeginItemUseSelection(struct SceneHudState *p)
{
    if (p->mode == 1) {
        SceneHud_RefreshActionIcons(p);
        Hud_SetInteractionCallback(p, PauseMenu_OnItemUseSelectionUpdate, 1);
        Inventory_InitializeSelectionGrid(p->actionInput, 1, 0);
        PauseMenu_ResetItemCursor(p);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        SceneHud_ShowActionPreview(p);
        PauseMenu_ClearSpriteFlags(p, 5, 1);
        MenuDisplay_SetPaletteOverrides(p, 1, 0, 0, 0);
    }
}
static inline void PauseMenu_BeginSortConfirmation(struct SceneHudState *p)
{
    PauseMenu_AddSpriteFlags(p, 5, 1);
    PauseMenu_AddSpriteFlags(p, 0x3b, 1);
    PauseMenu_OpenPrompt((s32)p->optionUpperEScript, 4, 0);
    PauseMenu_SetConfirmationIndicator(p, 1);
    PauseMenu_HidePromptIcons(p);
    Hud_SetInteractionCallback(p, PauseMenu_OnSortConfirmationUpdate, 1);
    MenuDisplay_SetPaletteOverrides(p, 0, 0, 1, 0);
}
void PauseMenu_UpdateItemActions(struct SceneHudState *p)
{
    PauseMenu_ShowPromptSprite(p, 8, 32);
    p->comparisonModifier = 0;
    MenuDisplay_UpdateActionPrompt(p, 4);
    if (p->actionCursor == 0x27)
        PauseMenu_SetPairedIcons(p, 1, 5);
    else
        PauseMenu_SetPairedIcons(p, 1, -1);
    if (gPadState[0].pressed & A_BUTTON) {
        Sound_PlaySong(0xdd);
        Hud_SaveSecondaryGridSelection(p->actionInput);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[4].position, p->actionCursor);
        if (p->actionCursor == 0x27) {
            PauseMenu_BeginSortConfirmation(p);
            return;
        }
        if (p->actionCursor == 0x20)
            PauseMenu_BeginActionSelection(p);
        else if (p->actionCursor == 0x26)
            PauseMenu_BeginSwapSelection(p);
        else if (p->actionCursor == 0x28)
            PauseMenu_BeginItemUseSelection(p);
        PauseMenu_ClearSpriteFlags(p, 5, 1);
        PauseMenu_ResetItemCursor(p);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
    } else if (SceneInput_NavigateGridKeys(p->actionInput, 0xc0)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[4].position, p->actionCursor);
        SceneHud_ShowActionPreview(p);
    }
}
