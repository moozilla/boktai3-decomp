#include "global.h"
#include "gba/io_reg.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/input.h"
int SceneInput_NavigateGridKeys(void *, int);
void SceneHud_GetActionIconPosition(struct ContactPosition *, int);
void SceneHud_ShowActionPreview(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
void SceneHud_ReturnToActionGrid(void *);
void Hud_SaveGridSelection(void *);
void SceneHud_UpdateActionSwap(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void PauseMenu_OnSwapSelectionUpdate(struct SceneHudState *p)
{
    if (SceneInput_NavigateGridKeys(p->actionInput, 0xf0)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        SceneHud_ShowActionPreview(p);
    }
    MenuDisplay_UpdateActionPrompt(p, 4);
    if (gPadState[0].pressed & B_BUTTON) {
        SceneHud_ReturnToActionGrid(p);
        Sound_PlaySong(0xde);
    } else if (gPadState[0].pressed & A_BUTTON) {
        Sound_PlaySong(0xdd);
        Hud_SaveGridSelection(p->actionInput);
        p->categoryWidgets[6].flags &= ~1;
        SceneHud_GetActionIconPosition(&p->categoryWidgets[6].position, p->actionSelection);
        Hud_SetInteractionCallback(p, SceneHud_UpdateActionSwap, 1);
    }
}
