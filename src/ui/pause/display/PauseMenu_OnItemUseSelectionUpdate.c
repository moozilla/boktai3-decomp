#include "global.h"
#include "gba/io_reg.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/input.h"
s32 SceneInput_NavigateGridKeys(void *, s32);
void SceneHud_GetActionIconPosition(void *, s32);
void SceneHud_ShowActionPreview(void *);
void MenuDisplay_UpdateActionPrompt(void *, s32);
void Hud_SaveGridSelection(void *);
s32 Inventory_GetQuantityByStorage(s32, s32);
void PauseMenu_AddSpriteFlags(void *, s32, s32);
void PauseMenu_OpenPrompt(u32, s32, s32);
void PauseMenu_SetConfirmationIndicator(void *, s32);
void MenuDisplay_SetPaletteOverrides(void *, s32, s32, s32, s32);
void Hud_SetInteractionCallback(void *, void (*)(void), s32);
void SceneHud_ResolveActionConfirmation(void);
void SceneHud_ReturnToActionGrid(void *);
void PauseMenu_OnItemUseSelectionUpdate(struct SceneHudState *p)
{
    if (SceneInput_NavigateGridKeys(p->actionInput, 0xf0)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        SceneHud_ShowActionPreview(p);
    }
    MenuDisplay_UpdateActionPrompt(p, 4);
    if (gPadState[0].pressed & A_BUTTON) {
        Hud_SaveGridSelection(p->actionInput);
        if (Inventory_GetQuantityByStorage(p->actionCategory, p->actionSelection) < 0)
            Sound_PlaySong(0x192);
        else {
            PauseMenu_AddSpriteFlags(p, 0x3b, 1);
            PauseMenu_OpenPrompt(p->optionUpperEScript, 2, 1);
            PauseMenu_SetConfirmationIndicator(p, 0);
            MenuDisplay_SetPaletteOverrides(p, 0, 0, 1, 0);
            Hud_SetInteractionCallback(p, SceneHud_ResolveActionConfirmation, 1);
        }
    } else if (gPadState[0].pressed & B_BUTTON) {
        Sound_PlaySong(0xde);
        SceneHud_ReturnToActionGrid(p);
    }
}
