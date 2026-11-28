#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "player/player.h"
void SceneHud_GetActionIconPosition(void *, u32);
s32 Inventory_GetQuantityByStorage(u32, u32);
s32 Selection_GetDisplayFrame(s32);
void PauseMenu_BeginSpriteMotion(struct SceneHudState *, u32, s32, u32, void *, void *, u32, u32);
s32 Div(s32, s32);
void Hud_SetInteractionCallback(struct SceneHudState *, void (*)(struct SceneHudState *), u32);
void SceneMenuPanel_FinishResultMotion(struct SceneHudState *);
// confidence=low: mode zero exchanges the proportions of two current vitals.
void PauseMenu_BeginVitalRatioExchange(struct SceneHudState *p, u32 mode)
{
    struct SceneVec from, to;
    s32 frame;
    p->categoryWidgets[p->actionSelection + 10].flags |= 1;
    SceneHud_GetActionIconPosition(&from, p->actionSelection);
    SceneHud_GetActionIconPosition(&to, p->actionCursor);
    frame = Selection_GetDisplayFrame(
        Inventory_GetQuantityByStorage(p->actionCategory, p->actionSelection));
    PauseMenu_BeginSpriteMotion(
        p, 0, frame, p->categoryWidgets[p->actionSelection + 10].paletteBank, &from, &to, 24, 16);
    if (mode == 0) {
        p->effectActive = 1;
        p->previousStatA = p->actionOwner->currentStatA;
        p->previousStatB = p->actionOwner->currentStatB;
        p->savedStatA =
            Div(p->actionOwner->maximumStatA * p->previousStatB, p->actionOwner->maximumStatB);
        if (!p->savedStatA && p->previousStatB)
            p->savedStatA = 1;
        p->savedStatB =
            Div(p->actionOwner->maximumStatB * p->previousStatA, p->actionOwner->maximumStatA);
        if (!p->savedStatB && p->previousStatA)
            p->savedStatB = 1;
        p->actionTransferBonus = 0;
    } else {
        p->effectActive = 2;
        p->previousStatA = p->actionOwner->currentStatA;
        p->previousStatB = p->actionOwner->currentStatB;
        p->savedStatA = 0;
        p->savedStatB = p->actionOwner->maximumStatB;
        p->actionTransferBonus = 1;
    }
    Sound_PlaySong(0x38a);
    Hud_SetInteractionCallback(p, SceneMenuPanel_FinishResultMotion, 1);
}
