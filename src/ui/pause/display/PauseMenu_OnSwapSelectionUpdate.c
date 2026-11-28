#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/input.h"
int SceneInput_NavigateGridKeys(void *, int);
void SceneHud_GetActionIconPosition(void *, int);
void SceneHud_ShowActionPreview(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
void SceneHud_ReturnToActionGrid(void *);
void Hud_SaveGridSelection(void *);
void SceneHud_UpdateActionSwap(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void PauseMenu_OnSwapSelectionUpdate(struct SceneHudState *p)
{
    if (SceneInput_NavigateGridKeys(p->actionInput, 0xf0)) {
        u8 *a = &p->categoryWidgets[5].position;
        SceneHud_GetActionIconPosition(a, p->actionCursor);
        SceneHud_ShowActionPreview(p);
    }
    MenuDisplay_UpdateActionPrompt(p, 4);
    if (gPadState[1] & 2) {
        SceneHud_ReturnToActionGrid(p);
        Sound_PlaySong(0xde);
    } else if (1 & gPadState[1]) {
        u8 *a;
        Sound_PlaySong(0xdd);
        Hud_SaveGridSelection(p->actionInput);
        p->categoryWidgets[6].flags &= ~1;
        a = &p->categoryWidgets[6].position;
        SceneHud_GetActionIconPosition(a, p->actionSelection);
        Hud_SetInteractionCallback(p, SceneHud_UpdateActionSwap, 1);
    }
}
