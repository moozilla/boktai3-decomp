#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
void PauseMenu_CloseTextWindows(void *);
void MessageWindow_SetBounds(s32, s32, s32, s32);
void Hud_SetupBackgroundLayer(void *, u32, s32, s32, u32);
void Hud_DrawDefaultHealthMeter(void *, s32, s32, s32);
void Hud_DrawDefaultEnergyMeter(void *, s32, s32, s32, u32, u32);
void Hud_DrawHeaderCounter(void);
void PauseMenu_HideAllSprites(void *);
void PauseMenu_ClearSpriteFlags(void *, s32, s32);
void PauseMenu_ShowPromptSprite(void *, s32, s32);
void PauseMenu_LoadSpriteKeyframe(void *, s32, s32);
void MenuDisplay_SnapshotValues(void *);
void MenuDisplay_DrawStatComparison(void *, s32, s32);
void SceneHud_InitializeActionInput(void *);
void SceneHud_LayoutActionGrid(void *);
void InventoryPanel_ShowStatusIcons(void *);
void InventoryPanel_DrawStatComparison(void *, s32, s32, s32, s32, s32);
void ScrollingDialogue_RequestShow(void);
void SceneHud_ShowActionPreview(void *);
void PauseMenu_SetPromptIconPositions(void *, s32, s32);
void MenuDisplay_UpdateActionPrompt(void *, s32);
void Hud_SetInteractionCallback(void *, void (*)(void), s32);
void PauseMenu_UpdateItemActions(void);
void MessageWindow_SetPalette(s32);
// Builds the item page (meters, header, sprites, stat comparison, action grid, prompt) and
// installs PauseMenu_UpdateItemActions; the item twin of PauseInventory_InitEquipmentPage.
void PauseInventory_InitItemPage(struct SceneHudState *p)
{
    PauseMenu_CloseTextWindows(p);
    p->actionCategory = 1;
    MessageWindow_SetBounds(2, 16, 28, 2);
    Hud_SetupBackgroundLayer(p, p->panelResource, 0, 6, p->panelConfig);
    Hud_DrawDefaultHealthMeter(p, 1, 2, 12);
    Hud_DrawDefaultEnergyMeter(p, 1, 2, 14, p->actionOwner->currentStatB,
                               p->actionOwner->maximumStatB);
    Hud_DrawHeaderCounter();
    PauseMenu_HideAllSprites(p);
    AnimSprite_Show(&p->categoryWidgets[0]);
    Anim_LoadKeyframe(&p->categoryWidgets[0], p->widgetResource, 0x53, 0);
    PauseMenu_ShowPromptSprite(p, 8, 32);
    PauseMenu_ClearSpriteFlags(p, 0x4d, 1);
    AnimSprite_Show(&p->categoryWidgets[8]);
    Anim_LoadKeyframe(&p->categoryWidgets[8], p->widgetResource, 0x64, 1);
    MenuDisplay_SnapshotValues(p);
    MenuDisplay_DrawStatComparison(p, 10, 6);
    SceneHud_InitializeActionInput(p);
    SceneHud_LayoutActionGrid(p);
    InventoryPanel_ShowStatusIcons(p);
    InventoryPanel_DrawStatComparison(p, 0, 0, 0, 1, 0);
    ScrollingDialogue_RequestShow();
    MessageWindow_SetPalette(0xEFDA);
    SceneHud_ShowActionPreview(p);
    PauseMenu_SetPromptIconPositions(p, 0, 0);
    MenuDisplay_UpdateActionPrompt(p, 4);
    Hud_SetInteractionCallback(p, PauseMenu_UpdateItemActions, 0);
}
