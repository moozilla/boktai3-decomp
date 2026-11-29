#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseInventory_BeginConsumableDiscardSelection(void *, s32);
void PauseInventory_UpdateDiscardBounce(struct SceneHudState *p)
{
    if (p->actionTransferDelay == 0)
        Sound_PlaySong(0x10e);
    if (++p->actionTransferDelay <= 11) {
        if ((p->actionTransferDelay >> 1) & 1)
            p->actionPanelWidgets[3].position.y = 0x68;
        else
            p->actionPanelWidgets[3].position.y = 0x68 - ((20 - p->actionTransferDelay) >> 3);
    } else if (p->actionTransferDelay <= 15) {
        p->actionPanelWidgets[3].position.y = 0x68;
    } else
        PauseInventory_BeginConsumableDiscardSelection(p, 0);
}
