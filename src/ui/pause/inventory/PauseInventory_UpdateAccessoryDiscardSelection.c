#include "global.h"
#include "engine/input.h"
// grid input for picking an accessory to discard; A opens the confirm prompt (buzz if empty or equipped) and B returns to actions
/* Tentative: accessory grid selection for the pause inventory discard flow. */
int SceneInput_NavigateGridKeys(void *, int);
void SceneHud_GetActionIconPosition(void *, int);
void PauseInventory_RefreshAccessoryDescription(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
void Hud_SaveGridSelection(void *);
s32 Inventory_GetAccessoryId(u32);
s32 GameState_IsAccessorySlotEquipped(u32);
void Sound_PlaySong(u32);
void PauseMenu_AddSpriteFlags(void *, s32, s32);
void PauseMenu_OpenPrompt(void *, s32, s32);
void PauseMenu_SetConfirmationIndicator(void *, s32);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void MenuDisplay_SetPaletteOverrides(void *, int, int, int, int);
void PauseInventory_ReturnToAccessoryActions(void *);
void MotionSequence_ResolveSelection(void);
void PauseInventory_UpdateAccessoryDiscardSelection(u8 *p)
{
    u8 *grid = p + 0x4384;
    if (SceneInput_NavigateGridKeys(grid, 0xF0)) {
        SceneHud_GetActionIconPosition(p + 0x1620, *(p + 0x4387));
        PauseInventory_RefreshAccessoryDescription(p);
        MenuDisplay_UpdateActionPrompt(p, 3);
    }
    if (gPadState[0].pressed & A_BUTTON) {
        u8 *slot;
        s32 equipped;
        Hud_SaveGridSelection(grid);
        slot = p + 0x438A;
        if (Inventory_GetAccessoryId(*slot) == -1 ||
            (equipped = GameState_IsAccessorySlotEquipped(*slot)) != 0) {
            Sound_PlaySong(0x192);
        } else {
            PauseMenu_AddSpriteFlags(p, 0x3B, 1);
            PauseMenu_OpenPrompt(*(void **)(p + 0x5C), 2, 1);
            PauseMenu_SetConfirmationIndicator(p, 0);
            Hud_SetInteractionCallback(p, MotionSequence_ResolveSelection, 1);
            MenuDisplay_SetPaletteOverrides(p, 0, 0, 1, equipped);
        }
    } else if (gPadState[0].pressed & B_BUTTON) {
        Sound_PlaySong(0xDE);
        PauseInventory_ReturnToAccessoryActions(p);
    }
}
