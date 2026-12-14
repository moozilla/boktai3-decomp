#include "global.h"
#include "ui/pause/scene_hud_display.h"
void MessageWindow_Clear(void);
void ScrollingDialogue_ClearScript(void);
void ScrollingDialogue_RequestHide(void);
void SceneHud_GetActionIconPosition(void *, u32);
s32 Inventory_GetQuantityByStorage(u32, u32);
s32 Selection_GetDisplayFrame(s32);
void PauseMenu_BeginSpriteMotion(struct SceneHudState *, u32, s32, u32, void *, void *, u32, u32);
void Sound_PlaySong(u32);
void Hud_SetInteractionCallback(struct SceneHudState *, void (*)(struct SceneHudState *), u32);
void SceneMenuPanel_AdvanceAfterMotion(struct SceneHudState *);
void PauseMenu_BeginTypeThirteenItemUse(struct SceneHudState *p)
{
    struct ContactPosition from, to;
    s32 frame;
    MessageWindow_Clear();
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_RequestHide();
    p->categoryWidgets[p->actionSelection + 10].flags |= 1;
    SceneHud_GetActionIconPosition(&from, p->actionSelection);
    SceneHud_GetActionIconPosition(&to, p->actionCursor);
    frame = Selection_GetDisplayFrame(
        Inventory_GetQuantityByStorage(p->actionCategory, p->actionSelection));
    PauseMenu_BeginSpriteMotion(p, 0, frame,
                                p->categoryWidgets[p->actionSelection + 10].paletteBank, &from, &to,
                                0x18, 0x10);
    Sound_PlaySong(0x38A);
    Hud_SetInteractionCallback(p, SceneMenuPanel_AdvanceAfterMotion, 1);
}
