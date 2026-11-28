#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
void PauseMenu_CloseTextWindows(void *);
void Hud_SetupBackgroundLayer(void *, u32, u32, u32, u32);
void PauseMenu_HideAllSprites(void *);
void PauseMenu_LoadSpriteKeyframe(void *, u32, u32);
void PauseMenu_ClearSpriteFlags(void *, u32, u32);
void PauseMenu_ShowPromptSprite(void *, u32, u32);
void Hud_DrawDefaultHealthMeter(void *, u32, u32, u32);
void Hud_DrawDefaultEnergyMeter(void *, u32, u32, u32, u32, u32);
void Hud_DrawHeaderCounter(void);
void InventoryPanel_UpdateSelectedUnlock(void *, u32, u32, u32, u32);
void InventoryPanel_UpdateSelectedEquipment(void *, u32, u32, u32, u32);
void MenuDisplay_SnapshotValues(void *);
void MenuDisplay_DrawStatComparison(void *, u32, u32);
void PauseInventory_InitItemCursors(void *);
void SceneHud_LayoutEquipmentGrid(void *);
void InventoryPanel_ShowStatusIcons(void *);
void SceneHud_RefreshEquipmentIcons(void *, u32);
void Hud_SetInteractionCallback(void *, void (*)(void), u32);
void Hud_UpdateInventoryMenuInput(void);
void PauseMenu_SetPromptIconPositions(void *, u32, s32);
void MenuDisplay_UpdateActionPrompt(void *, u32);
void MenuDisplay_SetPaletteOverrides(void *, u32, u32, u32, u32);
void ScrollingDialogue_HideImmediately(void);
void Hud_InitInventoryMenu(struct SceneHudState *s)
{
    PauseMenu_CloseTextWindows(s);
    Hud_SetupBackgroundLayer(s, s->panelResource, 0, 6, s->panelConfig);
    PauseMenu_HideAllSprites(s);
    PauseMenu_LoadSpriteKeyframe(s, 0, 0x55);
    PauseMenu_ClearSpriteFlags(s, 0x4D, 1);
    PauseMenu_LoadSpriteKeyframe(s, 8, 0x65);
    PauseMenu_ShowPromptSprite(s, 8, 0x20);
    Hud_DrawDefaultHealthMeter(s, 1, 2, 12);
    Hud_DrawDefaultEnergyMeter(s, 1, 2, 14, s->actionOwner->currentStatB,
                               s->actionOwner->maximumStatB);
    Hud_DrawHeaderCounter();
    InventoryPanel_UpdateSelectedUnlock(s, 8, 3, 0, 0);
    InventoryPanel_UpdateSelectedEquipment(s, 8, 4, 0, 0);
    MenuDisplay_SnapshotValues(s);
    MenuDisplay_DrawStatComparison(s, 10, 6);
    PauseInventory_InitItemCursors(s);
    SceneHud_LayoutEquipmentGrid(s);
    InventoryPanel_ShowStatusIcons(s);
    SceneHud_RefreshEquipmentIcons(s, 0);
    Hud_SetInteractionCallback(s, Hud_UpdateInventoryMenuInput, 0);
    PauseMenu_SetPromptIconPositions(s, 0, 0);
    MenuDisplay_UpdateActionPrompt(s, 2);
    MenuDisplay_SetPaletteOverrides(s, 0, 1, 0, 0);
    ScrollingDialogue_HideImmediately();
}
