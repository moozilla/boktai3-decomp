#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
#include "engine/engine.h"
s32 Mod(s32, s32);
void MessageWindow_Clear(void);
void ScrollingDialogue_ClearScript(void);
void ScrollingDialogue_RequestHide(void);
void SceneHud_GetActionIconPosition(void *, u32);
s32 Inventory_GetQuantityByStorage(u32, u32);
s32 Selection_GetDisplayFrame(s32);
void PauseMenu_BeginSpriteMotion(struct SceneHudState *, u32, s32, u32, void *, void *, u32, u32);
void Sound_PlaySong(u32);
void Hud_SetInteractionCallback(struct SceneHudState *, void (*)(struct SceneHudState *), u32);
void SceneHud_AnimateActionResult(struct SceneHudState *);
static inline s32 Panel_RandomPercent(void)
{
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    return Mod(*(gRandomIndex + gRandomTable), 100);
}
void PauseDisplay_BeginRandomTransition(struct SceneHudState *p)
{
    struct ContactPosition from, to;
    s32 frame;
    p->categoryWidgets[p->actionSelection + 10].flags |= 1;
    SceneHud_GetActionIconPosition(&from, p->actionSelection);
    SceneHud_GetActionIconPosition(&to, p->actionCursor);
    frame = Selection_GetDisplayFrame(
        Inventory_GetQuantityByStorage(p->actionCategory, p->actionSelection));
    PauseMenu_BeginSpriteMotion(p, 0, frame,
                                p->categoryWidgets[p->actionSelection + 10].paletteBank, &from, &to,
                                0x18, 0x10);
    Sound_PlaySong(0x38A);
    if (p->actionOwner->actionMode == PLAYER_MODE_SABATA)
        p->actionTransferBonus = 1;
    else if (Panel_RandomPercent() < 20)
        p->actionTransferBonus = 1;
    else
        p->actionTransferBonus = 0;
    Hud_SetInteractionCallback(p, SceneHud_AnimateActionResult, 1);
}
