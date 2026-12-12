#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseMenu_SmoothPoint(void *, void *, s32);
void MenuDisplay_InterpolateActivePairPositions(void *, s32);
void Inventory_SwapAccessorySlots(s32, s32);
void PauseInventory_BeginAccessorySwapSelection(void *, s32);
void PauseInventory_UpdateAccessorySwapAnimation(struct SceneHudState *p)
{
    if (!p->actionTransferDelay)
        Sound_PlaySong(0x38a);
    p->actionTransferDelay++;
    if (p->actionTransferDelay <= 11) {
        s32 n = 12 - p->actionTransferDelay;
        PauseMenu_SmoothPoint(&p->motionWidgets[0].position, &p->actionTargets[0], n);
        PauseMenu_SmoothPoint(&p->motionWidgets[1].position, &p->actionTargets[1], n);
        MenuDisplay_InterpolateActivePairPositions(p, n);
    } else {
        p->motionWidgets[0].flags |= 1;
        p->motionWidgets[1].flags |= 1;
        p->transferWidgets[0].flags |= 1;
        p->transferWidgets[1].flags |= 1;
        Inventory_SwapAccessorySlots(p->actionSelection, p->actionCursor);
        PauseInventory_BeginAccessorySwapSelection(p, 0);
    }
}
