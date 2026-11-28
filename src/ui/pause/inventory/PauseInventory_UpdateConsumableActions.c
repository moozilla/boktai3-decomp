#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/input.h"
void PauseMenu_ShowPromptSprite(void *, s32, s32);
void Hud_SaveSecondaryGridSelection(void *);
void SceneHud_GetActionIconPosition(void *, s32);
void PauseInventory_BeginConsumableSortConfirmation(void *);
void SceneHud_OpenStatComparison(void *, s32);
void PauseInventory_BeginConsumableSwapSelection(void *, s32);
void PauseInventory_BeginConsumableDiscardSelection(void *, s32);
void PauseMenu_ClearSpriteFlags(void *, s32, s32);
void PauseMenu_ResetItemCursor(void *);
s32 SceneInput_NavigateGridKeys(void *, s32);
void PauseInventory_RefreshConsumableDescription(void *);
void MenuDisplay_UpdateActionPrompt(void *, s32);
void PauseInventory_UpdateConsumableActions(struct SceneHudState *p)
{
    PauseMenu_ShowPromptSprite(p, 8, 32);
    p->comparisonModifier = 0;
    if (1 & gPadState[1]) {
        Sound_PlaySong(0xdd);
        Hud_SaveSecondaryGridSelection(p->actionInput);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[4].position, p->actionCursor);
        if (p->actionCursor == 0x27) {
            PauseInventory_BeginConsumableSortConfirmation(p);
            return;
        }
        if (p->actionCursor == 0x20)
            SceneHud_OpenStatComparison(p, 1);
        else if (p->actionCursor == 0x26)
            PauseInventory_BeginConsumableSwapSelection(p, 1);
        else if (p->actionCursor == 0x28)
            PauseInventory_BeginConsumableDiscardSelection(p, 1);
        PauseMenu_ClearSpriteFlags(p, 5, 1);
        PauseMenu_ResetItemCursor(p);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
    } else if (SceneInput_NavigateGridKeys(p->actionInput, 0xc0)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[4].position, p->actionCursor);
        PauseInventory_RefreshConsumableDescription(p);
        MenuDisplay_UpdateActionPrompt(p, 3);
    }
}
