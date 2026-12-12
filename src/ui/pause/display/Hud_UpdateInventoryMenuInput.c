#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "engine/input.h"
void PauseMenu_ShowPromptSprite(void *, s32, s32);
void Hud_SaveSecondaryGridSelection(void *);
void SceneHud_GetActionIconPosition(void *, s32);
void MotionSequence_BeginResetPrompt(void *);
void PauseInventory_BeginItemUseSelection(void *, s32);
void PauseInventory_BeginItemSwapSelection(void *, s32);
void PauseInventory_BeginItemDiscardSelection(void *, s32);
void PauseMenu_ClearSpriteFlags(void *, s32, s32);
void PauseMenu_ResetItemCursor(void *);
s32 SceneInput_NavigateGridKeys(void *, s32);
void SceneHud_ShowEquipmentDetails(void *);
void MenuDisplay_UpdateActionPrompt(void *, s32);
void Hud_UpdateInventoryMenuInput(struct SceneHudState *p)
{
    PauseMenu_ShowPromptSprite(p, 8, 32);
    p->comparisonModifier = 0;
    if (1 & gPadState[0].pressed) {
        Sound_PlaySong(0xdd);
        Hud_SaveSecondaryGridSelection(p->actionInput);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[4].position, p->actionCursor);
        if (p->actionCursor == 0x27) {
            MotionSequence_BeginResetPrompt(p);
            return;
        }
        if (p->actionCursor == 0x20)
            PauseInventory_BeginItemUseSelection(p, 1);
        else if (p->actionCursor == 0x26)
            PauseInventory_BeginItemSwapSelection(p, 1);
        else if (p->actionCursor == 0x28)
            PauseInventory_BeginItemDiscardSelection(p, 1);
        PauseMenu_ClearSpriteFlags(p, 5, 1);
        PauseMenu_ResetItemCursor(p);
        SceneHud_GetActionIconPosition(&p->categoryWidgets[5].position, p->actionCursor);
    } else if (SceneInput_NavigateGridKeys(p->actionInput, 0xc0)) {
        SceneHud_GetActionIconPosition(&p->categoryWidgets[4].position, p->actionCursor);
        SceneHud_ShowEquipmentDetails(p);
        MenuDisplay_UpdateActionPrompt(p, 2);
    }
}
