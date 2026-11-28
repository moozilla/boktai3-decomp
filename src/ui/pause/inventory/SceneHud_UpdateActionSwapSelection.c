#include "global.h"
#include "ui/pause/scene_hud_display.h"
void Hud_SetInteractionCallback(void *, void (*)(void), int);
u32 MenuDisplay_CanSwapCategoryEntries(void *, u32, u32, u32);
void MenuDisplay_UpdateActionPrompt(void *, int);
int SceneInput_NavigateGridKeys(void *, int);
void Hud_RestoreGridSelection(u8 *);
void Hud_SetGridPosition(void *, int, int);
void SceneHud_GetActionIconPosition(void *, int);
void PauseInventory_GetConsumableCursorPosition(void *, u8 *);
void PauseInventory_RefreshConsumableDescription(void *);
s32 Inventory_GetConsumableId(u32);
void MenuDisplay_BeginActionTransfer(void *, s32);
void SceneHud_PrepareActionTransferToSlot(void *, s32, s32, s32);
void PauseInventory_UpdateConsumableSwapAnimation(void);
void PauseInventory_UpdateConsumableOptionSelection(void);
void SceneHud_UpdateActionSwapSelection(struct SceneHudState *p)
{
    if (SceneInput_NavigateGridKeys(p->actionInput, 0xF0)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        PauseInventory_RefreshConsumableDescription(p);
        MenuDisplay_UpdateActionPrompt(p, 3);
    }
    if (gPadState[1] & 1) {
        if (!MenuDisplay_CanSwapCategoryEntries(p, p->actionCursor, p->actionSelection, 3)) {
            Sound_PlaySong(0x192);
            return;
        }
        Sound_PlaySong(0x38A);
        if (Inventory_GetConsumableId(p->actionSelection) >= 0)
            SceneHud_PrepareActionTransferToSlot(p, 0, p->actionSelection, p->actionCursor);
        if (Inventory_GetConsumableId(p->actionCursor) >= 0)
            SceneHud_PrepareActionTransferToSlot(p, 1, p->actionCursor, p->actionSelection);
        p->categoryWidgets[p->actionSelection + 10].flags |= 1;
        p->categoryWidgets[p->actionCursor + 10].flags |= 1;
        MenuDisplay_BeginActionTransfer(p, 3);
        Hud_SetInteractionCallback(p, PauseInventory_UpdateConsumableSwapAnimation, 1);
    } else if (gPadState[1] & 2) {
        Hud_SetInteractionCallback(p, PauseInventory_UpdateConsumableOptionSelection, 1);
        p->categoryWidgets[6].flags |= 1;
        Hud_RestoreGridSelection(p->actionInput);
        Hud_SetGridPosition(p->actionInput, p->actionInput[1], p->actionInput[2]);
        PauseInventory_GetConsumableCursorPosition(&p->categoryWidgets[5].position, p->actionInput);
        Sound_PlaySong(0xDE);
    }
}
