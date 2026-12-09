#include "global.h"

/* tentative: per-frame input callback of the stat comparison screen */

#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"
#include "engine/input.h"
struct StatTransferProfile {
    u8 data[16];
};
extern const struct StatTransferProfile gConsumableDefinitions[];
void MenuDisplay_UpdateActionPrompt(void *, int);
int SceneInput_NavigateGridKeys(void *, int);
void SceneHud_GetActionIconPosition(void *, int);
void PauseInventory_RefreshConsumableDescription(void *);
void Hud_SaveGridSelection(void *);
s32 Inventory_GetConsumableId(u32);
s32 Player_GetCandidateAttribute(s32, s32);
s32 Player_GetCurrentAttribute(s32);
void SceneHud_DrawComparisonBars(void *, s32, s32, s16 *);
void InventoryPanel_DrawStatComparison(void *, int, int, int, int, int);
s32 GameState_IsConsumableSlotEquipped(u32);
void GameState_UnequipConsumableSlot(u32);
void Player_RefreshEquipmentWithOptions(void *, const void *, s32);
void MenuDisplay_SnapshotValues(void *);
void MenuDisplay_DrawStatComparison(void *, s32, s32);
void PauseInventory_RefreshConsumableIcons(void *);
void SceneHud_PrepareActionTransfer(void *, int, int);
void SceneHud_TickStatTransfer(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void PauseInventory_ClearConsumableEffects(void *);
void PauseInventory_ReturnToConsumableActions(void *);
void SceneHud_UpdateStatComparison(struct SceneHudState *p)
{
    s16 differences[3];
    s16 *end;
    s32 zero = 0;
    s32 i;
    s32 none;
    u32 slot;
    end = &differences[2];
    do {
        *end-- = zero;
    } while ((s32)end >= (s32)differences);
    none = -1;
    MenuDisplay_UpdateActionPrompt(p, 3);
    if (SceneInput_NavigateGridKeys(p->actionInput, 240)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        PauseInventory_RefreshConsumableDescription(p);
        Hud_SaveGridSelection(p->actionInput);
        for (i = 0; i < 3; i++) {
            s32 value = Player_GetCandidateAttribute(i, Inventory_GetConsumableId(p->actionCursor));
            differences[i] = value - Player_GetCurrentAttribute(i);
        }
        SceneHud_DrawComparisonBars(p, 10, 6, differences);
        InventoryPanel_DrawStatComparison(p, 0, 0, 1, 0, differences[2]);
    } else if (gPadState[1] & 1) {
        slot = p->actionCursor;
        if (Inventory_GetConsumableId(slot) == none) {
            Sound_PlaySong(0x192);
        } else if (GameState_IsConsumableSlotEquipped(slot)) {
            GameState_UnequipConsumableSlot(slot);
            Sound_PlaySong(0xDD);
            Player_RefreshEquipmentWithOptions(
                p->actionOwner, &gConsumableDefinitions[p->comparisonProfiles[gGameState->party[0]]], none);
            MenuDisplay_SnapshotValues(p);
            MenuDisplay_DrawStatComparison(p, 10, 6);
            PauseInventory_RefreshConsumableIcons(p);
            for (i = 0; i < 3; i++) {
                s32 value =
                    Player_GetCandidateAttribute(i, Inventory_GetConsumableId(p->actionCursor));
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
    } else if (gPadState[1] & 2) {
        PauseInventory_ClearConsumableEffects(p);
        Sound_PlaySong(0xDE);
        PauseInventory_ReturnToConsumableActions(p);
    }
}
