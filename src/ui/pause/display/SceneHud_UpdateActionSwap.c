#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/input.h"
int SceneInput_NavigateGridKeys(void *, int);
void SceneHud_GetActionIconPosition(void *, int);
void SceneHud_ShowActionPreview(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
u32 MenuDisplay_CanSwapCategoryEntries(void *, u32, u32, u32);
s32 Inventory_GetQuantityByStorage(u32, u32);
void SceneHud_BeginActionIconMotion(void *, int, int, int);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void SceneHud_FinishActionSlide(void);
void PauseMenu_OnSwapSelectionUpdate(void);
void Hud_RestoreGridSelection(void *);
void Hud_SetGridPosition(void *, int, int);
void SceneHud_UpdateActionSwap(struct SceneHudState *p)
{
    if (SceneInput_NavigateGridKeys(p->actionInput, 240)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        SceneHud_ShowActionPreview(p);
    }
    MenuDisplay_UpdateActionPrompt(p, 4);
    if (gPadState[0].pressed & A_BUTTON) {
        if (!MenuDisplay_CanSwapCategoryEntries(p, p->actionCursor, p->actionSelection, 4)) {
            Sound_PlaySong(0x192);
        } else {
            Sound_PlaySong(0x38A);
            if (Inventory_GetQuantityByStorage(p->actionCategory, p->actionSelection) >= 0)
                SceneHud_BeginActionIconMotion(p, 0, p->actionSelection, p->actionCursor);
            if (Inventory_GetQuantityByStorage(p->actionCategory, p->actionCursor) >= 0)
                SceneHud_BeginActionIconMotion(p, 1, p->actionCursor, p->actionSelection);
            p->categoryWidgets[p->actionSelection + 10].flags |= 1;
            p->categoryWidgets[p->actionCursor + 10].flags |= 1;
            Hud_SetInteractionCallback(p, SceneHud_FinishActionSlide, 1);
        }
    } else if (gPadState[0].pressed & B_BUTTON) {
        Hud_SetInteractionCallback(p, PauseMenu_OnSwapSelectionUpdate, 1);
        Hud_RestoreGridSelection(p->actionInput);
        Hud_SetGridPosition(p->actionInput, p->actionInput[1], p->actionInput[2]);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        AnimSprite_Hide(&p->categoryWidgets[6]);
        SceneHud_ShowActionPreview(p);
        Sound_PlaySong(222);
    }
}
