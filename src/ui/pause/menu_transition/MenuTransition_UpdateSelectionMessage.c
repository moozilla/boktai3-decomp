#define MenuTransition_SetCallback Hud_SetInteractionCallback
#include "global.h"
#include "engine/input.h"
#include "ui/pause/scene_hud_display.h"
void Hud_SetInteractionCallback(void *, void (*)(struct SceneHudState *), int);
void MessageWindow_Clear(void);
s32 MessageWindow_SetDisplayMode(s32);
s32 MessageWindow_SetMessageTable(const void *);
s32 MessageWindow_ShowMessage(s32);
s32 MessageWindow_SetBounds(s32, s32, s32, s32);
void MenuTransition_UpdateSelectionFade(struct SceneHudState *);
void MenuTransition_UpdateSelectionMessage(struct SceneHudState *p)
{
    if (p->actionTransferDelay == 0) {
        MessageWindow_SetMessageTable(p->actionTextScript);
        MessageWindow_SetDisplayMode(1);
        MessageWindow_SetBounds(0, 16, 30, 4);
        MessageWindow_ShowMessage(p->actionTransferBonus + 0x6e);
    }
    ++p->actionTransferDelay;
    if (p->actionTransferDelay > 89 || (p->actionTransferDelay > 15 && (gPadState[1] & 1))) {
        p->categoryWidgets[p->actionSelection + 10].flags |= 1;
        MessageWindow_Clear();
        Hud_SetInteractionCallback(p, MenuTransition_UpdateSelectionFade, 1);
    }
}
