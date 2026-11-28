#define MenuTransition_SetCallback Hud_SetInteractionCallback
#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
void SceneHud_RefreshActionIcons(struct SceneHudState *);
void SceneHud_UpdateActionSelection(struct SceneHudState *);
void Hud_SetInteractionCallback(struct SceneHudState *, void (*)(struct SceneHudState *), int);
void Inventory_InitializeSelectionGrid(void *, int, int);
void SceneHud_GetActionIconPosition(void *, int);
void SceneHud_ShowActionPreview(struct SceneHudState *);
void Hud_SaveGridSelection(void *);
void InventoryPanel_ShowStatusIcons(struct SceneHudState *);
void MenuDisplay_UpdateActionPrompt(struct SceneHudState *, int);
void InventoryPanel_DrawStatComparison(struct SceneHudState *, int, int, int, int, int);
void MenuDisplay_SetPaletteOverrides(struct SceneHudState *, int, int, int, int);
s32 PauseMenu_TickPaletteBlend(struct SceneHudState *);
void PauseMenu_ApplyItemSlot(struct SceneHudState *, u32);
void Hud_DrawDefaultHealthMeter(struct SceneHudState *, u32, u32, u32);
void Hud_DrawDefaultEnergyMeter(struct SceneHudState *, s32, s32, s32, s32, s32);
void MenuTransition_UpdateWidgetFlicker(struct SceneHudState *p)
{
    if (p->actionTransferDelay > 16)
        PauseMenu_TickPaletteBlend(p);
    if ((p->actionTransferDelay & 7) < 7 - (p->actionTransferDelay >> 3)) {
        p->actionOwner->currentStatA = p->previousStatA;
        p->actionOwner->currentStatB = p->previousStatB;
    } else {
        p->actionOwner->currentStatA = p->savedStatA;
        p->actionOwner->currentStatB = p->savedStatB;
    }
    Hud_DrawDefaultHealthMeter(p, 1, 5, 3);
    Hud_DrawDefaultEnergyMeter(p, 1, 5, 4, p->actionOwner->currentStatB,
                               p->actionOwner->maximumStatB);
    if (++p->actionTransferDelay > 55) {
        PauseMenu_ApplyItemSlot(p, p->actionSelection);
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
