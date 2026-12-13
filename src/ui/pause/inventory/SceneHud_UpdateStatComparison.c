#include "system/inventory/accessory.h"
#include "global.h"

/* tentative: per-frame input callback of the stat comparison screen */

#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
#include "engine/input.h"
void MenuDisplay_UpdateActionPrompt(void *, int);
int SceneInput_NavigateGridKeys(void *, int);
void SceneHud_GetActionIconPosition(void *, int);
void PauseInventory_RefreshAccessoryDescription(void *);
void Hud_SaveGridSelection(void *);
s32 Inventory_GetAccessoryId(u32);
s32 Player_GetCandidateAttribute(s32, s32);
s32 Player_GetCurrentAttribute(s32);
void SceneHud_DrawComparisonBars(void *, s32, s32, s16 *);
void InventoryPanel_DrawStatComparison(void *, int, int, int, int, int);
s32 GameState_IsAccessorySlotEquipped(u32);
void GameState_UnequipAccessorySlot(u32);
void Player_RefreshEquipmentWithOptions(void *, const void *, s32);
void MenuDisplay_SnapshotValues(void *);
void MenuDisplay_DrawStatComparison(void *, s32, s32);
void PauseInventory_RefreshAccessoryIcons(void *);
void SceneHud_PrepareActionTransfer(void *, int, int);
void SceneHud_TickStatTransfer(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void PauseInventory_ClearAccessoryEffects(void *);
void PauseInventory_ReturnToAccessoryActions(void *);
void SceneHud_UpdateStatComparison(struct SceneHudState *p)
{
    s16 differences[3];
    s32 i;
    u32 slot;

    for (i = 0; i < 3; i++)
        differences[i] = 0;
    MenuDisplay_UpdateActionPrompt(p, 3);
    if (SceneInput_NavigateGridKeys(p->actionInput, 240)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        PauseInventory_RefreshAccessoryDescription(p);
        Hud_SaveGridSelection(p->actionInput);
        for (i = 0; i < 3; i++) {
            s32 value = Player_GetCandidateAttribute(i, Inventory_GetAccessoryId(p->actionCursor));
            differences[i] = value - Player_GetCurrentAttribute(i);
        }
        SceneHud_DrawComparisonBars(p, 10, 6, differences);
        InventoryPanel_DrawStatComparison(p, 0, 0, 1, 0, differences[2]);
    } else if (gPadState[0].pressed & A_BUTTON) {
        slot = p->actionCursor;
        if (Inventory_GetAccessoryId(slot) == -1) {
            Sound_PlaySong(0x192);
        } else if (GameState_IsAccessorySlotEquipped(slot)) {
            GameState_UnequipAccessorySlot(slot);
            Sound_PlaySong(0xDD);
            Player_RefreshEquipmentWithOptions(
                p->actionOwner,
                &gAccessoryDefinitions
                    [p->comparisonAccessoryIds[gGameState->equippedAccessorySlots[0]]],
                -1);
            MenuDisplay_SnapshotValues(p);
            MenuDisplay_DrawStatComparison(p, 10, 6);
            PauseInventory_RefreshAccessoryIcons(p);
            for (i = 0; i < 3; i++) {
                s32 value =
                    Player_GetCandidateAttribute(i, Inventory_GetAccessoryId(p->actionCursor));
                differences[i] = value - Player_GetCurrentAttribute(i);
            }
            SceneHud_DrawComparisonBars(p, 10, 6, differences);
            InventoryPanel_DrawStatComparison(p, 0, 0, 1, 0, differences[2]);
        } else {
            Sound_PlaySong(0xDD);
            Hud_SaveGridSelection(p->actionInput);
            SceneHud_PrepareActionTransfer(p, 0, p->actionSelection);
            Hud_SetInteractionCallback(p, SceneHud_TickStatTransfer, 1);
        }
    } else if (gPadState[0].pressed & B_BUTTON) {
        PauseInventory_ClearAccessoryEffects(p);
        Sound_PlaySong(0xDE);
        PauseInventory_ReturnToAccessoryActions(p);
    }
}
