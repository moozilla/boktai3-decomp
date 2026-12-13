#include "global.h"
#include "ui/pause/scene_hud_display.h"
int SceneInput_NavigateGridKeys(void *, int);
void SceneHud_GetActionIconPosition(void *, int);
void PauseInventory_RefreshAccessoryDescription(void *);
void MenuDisplay_UpdateActionPrompt(void *, int);
void PauseMenu_SetPairedIcons(void *, int, int);
void PauseInventory_ReturnToAccessoryActions(void *);
void Hud_SaveGridSelection(void *);
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void SceneHud_UpdateActionSwapSelection(void);
void Sound_PlaySong(u32);
void PauseInventory_UpdateAccessoryOptionSelection(struct SceneHudState *p)
{
    if (SceneInput_NavigateGridKeys(p->actionInput, 0xF0)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
        PauseInventory_RefreshAccessoryDescription(p);
        MenuDisplay_UpdateActionPrompt(p, 3);
    }
    PauseMenu_SetPairedIcons(p, 1, 4);
    if (gPadState[0].pressed & B_BUTTON) {
        Sound_PlaySong(0xDE);
        PauseInventory_ReturnToAccessoryActions(p);
    } else if (gPadState[0].pressed & A_BUTTON) {
        Sound_PlaySong(0xDD);
        Hud_SaveGridSelection(p->actionInput);
        p->categoryWidgets[6].flags &= ~1;
        SceneHud_GetActionIconPosition(&p->categoryWidgets[6].position, p->actionSelection);
        Hud_SetInteractionCallback(p, SceneHud_UpdateActionSwapSelection, 1);
    }
}
