#include "global.h"
#include "ui/pause/scene_hud_display.h"

int SceneInput_NavigateGridKeys(void *, int);
void SceneHud_GetActionIconPosition(void *, int);
void SceneHud_ShowEquipmentDetails(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
u32 MenuDisplay_CanSwapCategoryEntries(void *, u32, u32, u32);
s32 Inventory_GetEquipmentId(u32);
void SceneHud_InitEquipmentTransfer(void *, s32, s32, s32);
void MenuDisplay_BeginActionTransfer(void *, int);
void Hud_UpdateInventorySwapAnimation(void);
void PauseInventory_UpdateItemSwapSelection(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void Hud_RestoreGridSelection(void *);
void Hud_SetGridPosition(void *, int, int);
void PauseInventory_GetItemCursorPosition(void *, void *);
void SceneHud_TickEquipmentSwap(struct SceneHudState *p)
{
    if (SceneInput_NavigateGridKeys(p->actionInput, 0xf0)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        SceneHud_ShowEquipmentDetails(p);
        MenuDisplay_UpdateActionPrompt(p, 2);
    }
    if (gPadState[0].pressed & A_BUTTON) {
        if (!MenuDisplay_CanSwapCategoryEntries(p, p->actionCursor, p->actionSelection, 2))
            Sound_PlaySong(0x192);
        else {
            Sound_PlaySong(0x38a);
            if (Inventory_GetEquipmentId(p->actionSelection) != 0xff)
                SceneHud_InitEquipmentTransfer(p, 0, p->actionSelection, p->actionCursor);
            if (Inventory_GetEquipmentId(p->actionCursor) != 0xff)
                SceneHud_InitEquipmentTransfer(p, 1, p->actionCursor, p->actionSelection);
            p->categoryWidgets[p->actionSelection + 10].flags |= 1;
            p->categoryWidgets[p->actionCursor + 10].flags |= 1;
            MenuDisplay_BeginActionTransfer(p, 2);
            Hud_SetInteractionCallback(p, Hud_UpdateInventorySwapAnimation, 1);
        }
    } else if (gPadState[0].pressed & B_BUTTON) {
        Hud_SetInteractionCallback(p, PauseInventory_UpdateItemSwapSelection, 1);
        p->categoryWidgets[6].flags |= 1;
        Hud_RestoreGridSelection(p->actionInput);
        Hud_SetGridPosition(p->actionInput, p->actionInput[1], p->actionInput[2]);
        PauseInventory_GetItemCursorPosition(&p->categoryWidgets[5].position, p->actionInput);
        Sound_PlaySong(0xde);
    }
}
