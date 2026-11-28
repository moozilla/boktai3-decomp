#define MenuTransition_SetCallback Hud_SetInteractionCallback
#include "global.h"
#include "engine/input.h"
#include "ui/pause/scene_hud_display.h"
void Hud_SetInteractionCallback(void *, void (*)(struct SceneHudState *), int);
void Hud_InitSelectionBounds(u32, u32);
void PauseMenu_ApplyItemSlot(void *, u32);
void MenuTransition_FinishSelectionMessage(struct SceneHudState *);
void MenuTransition_UpdateSelectionFade(struct SceneHudState *p)
{
    if (p->actionTransferDelay == 0) {
        PauseMenu_ApplyItemSlot(p, p->actionSelection);
        p->motionWidgets[0].flags |= 1;
        if (p->actionTransferBonus)
            Sound_PlaySong(0x27f);
        else
            Sound_PlaySong(0x27e);
    }
    if (p->actionTransferBonus)
        Hud_InitSelectionBounds(p->actionTransferDelay + 16, 0);
    else
        Hud_InitSelectionBounds(p->actionTransferDelay + 16, 0x7fff);
    if (++p->actionTransferDelay > 48)
        Hud_SetInteractionCallback(p, MenuTransition_FinishSelectionMessage, 1);
}
