#include "global.h"
#include "ui/pause/scene_hud_display.h"
void PauseMenu_SmoothPoint(void *, void *, u32);
void PauseMenu_AddSpriteFlags(void *, u32, u32);
void Hud_SetInteractionCallback(void *, void (*)(void), u32);
void PauseInventory_UpdateDiscardBounce(void);
void PauseInventory_UpdateConsumableDiscardAnimation(struct SceneHudState *p)
{
    if (p->actionTransferDelay == 0)
        Sound_PlaySong(0x38A);
    p->actionTransferDelay++;
    if (p->actionTransferDelay <= 0xb) {
        PauseMenu_SmoothPoint(&p->motionWidgets[0].position, &p->actionTargets[0],
                              0xc - p->actionTransferDelay);
    } else {
        PauseMenu_AddSpriteFlags(p, 0x3c, 1);
        Hud_SetInteractionCallback(p, PauseInventory_UpdateDiscardBounce, 1);
    }
}
