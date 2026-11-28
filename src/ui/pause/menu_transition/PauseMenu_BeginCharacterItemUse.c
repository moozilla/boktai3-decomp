#include "global.h"
#include "engine/input.h"
#include "ui/pause/scene_hud_display.h"
void MessageWindow_Clear(void);
void ScrollingDialogue_ClearScript(void);
void ScrollingDialogue_RequestHide(void);
void MenuTransition_UpdateSelectionMessage(struct SceneHudState *);
void Hud_SetInteractionCallback(void *, void (*)(void), u32);
void PauseMenu_BeginCharacterItemUse(struct SceneHudState *p, u32 value)
{
    p->actionTransferBonus = value;
    MessageWindow_Clear();
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_RequestHide();
    Hud_SetInteractionCallback(p, MenuTransition_UpdateSelectionMessage, 1);
}
