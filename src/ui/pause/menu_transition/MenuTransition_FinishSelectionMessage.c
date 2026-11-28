#define MenuTransition_SetCallback Hud_SetInteractionCallback
#include "global.h"
#include "engine/input.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_RefreshActionIcons(void *);
void SceneHud_UpdateActionSelection(struct SceneHudState *);
void Hud_SetInteractionCallback(void *, void (*)(struct SceneHudState *), int);
void Inventory_InitializeSelectionGrid(void *, int, int);
void SceneHud_GetActionIconPosition(void *, int);
void SceneHud_ShowActionPreview(void *);
void Hud_SaveGridSelection(void *);
void InventoryPanel_ShowStatusIcons(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
void InventoryPanel_DrawStatComparison(void *, int, int, int, int, int);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
s32 MessageWindow_SetDisplayMode(s32);
s32 MessageWindow_SetMessageTable(const void *);
s32 MessageWindow_ShowMessage(s32);
s32 MessageWindow_SetBounds(s32, s32, s32, s32);
void MenuTransition_FinishSelectionMessage(struct SceneHudState *p)
{
    if (p->actionTransferDelay == 0) {
        MessageWindow_SetMessageTable(p->actionTextScript);
        MessageWindow_SetDisplayMode(1);
        MessageWindow_SetBounds(0, 16, 30, 4);
        MessageWindow_ShowMessage(p->actionTransferBonus + 0x72);
    }
    ++p->actionTransferDelay;
    if (p->actionTransferDelay > 89 || (p->actionTransferDelay > 15 && (gPadState[1] & 1))) {
        p->motionWidgets[0].rotation = 0;
        p->motionWidgets[0].flags = (p->motionWidgets[0].flags & ~2) | 1;
        MessageWindow_SetDisplayMode(1);
        MessageWindow_SetBounds(0, 16, 30, 2);
        SceneHud_RefreshActionIcons(p);
        Hud_SetInteractionCallback(p, SceneHud_UpdateActionSelection, 1);
        Inventory_InitializeSelectionGrid(p->actionInput, 1, 0);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        SceneHud_ShowActionPreview(p);
        Hud_SaveGridSelection(p->actionInput);
        InventoryPanel_ShowStatusIcons(p);
        MenuDisplay_UpdateActionPrompt(p, 4);
        InventoryPanel_DrawStatComparison(p, 0, 0, 0, 1, 0);
        MenuDisplay_SetPaletteOverrides(p, 1, 0, 0, 0);
    }
}
