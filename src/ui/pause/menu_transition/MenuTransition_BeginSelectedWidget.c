#define MenuTransition_SetCallback Hud_SetInteractionCallback
#include "global.h"
#include "ui/pause/scene_hud_display.h"
void MessageWindow_Clear(void);
void ScrollingDialogue_ClearScript(void);
void ScrollingDialogue_RequestHide(void);
void SceneHud_GetActionIconPosition(void *, u32);
s32 Inventory_GetQuantityByStorage(u32, u32);
s32 Selection_GetDisplayFrame(s32);
void PauseMenu_BeginSpriteMotion(struct SceneHudState *, u32, s32, u32, void *, void *, u32, u32);
void Hud_SetInteractionCallback(struct SceneHudState *, void (*)(struct SceneHudState *), u32);
void SceneMenuPanel_FinishMotionDelay(struct SceneHudState *);
void MenuTransition_BeginSelectedWidget(struct SceneHudState *p)
{
    struct SceneVec from;
    struct SceneInputPackedPosition to;
    s32 frame;
    MessageWindow_Clear();
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_RequestHide();
    p->categoryWidgets[p->actionSelection + 10].flags |= 1;
    to.x = 16;
    to.y = 48;
    to.z = 0;
    SceneHud_GetActionIconPosition(&from, p->actionSelection);
    frame = Selection_GetDisplayFrame(
        Inventory_GetQuantityByStorage(p->actionCategory, p->actionSelection));
    PauseMenu_BeginSpriteMotion(p, 0, frame,
                                p->categoryWidgets[p->actionSelection + 10].paletteBank, &from, &to,
                                0x18, 0x10);
    Hud_SetInteractionCallback(p, SceneMenuPanel_FinishMotionDelay, 1);
}
