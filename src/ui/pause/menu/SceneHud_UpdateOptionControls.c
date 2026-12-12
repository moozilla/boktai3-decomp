#include "global.h"
#include "gba/io_reg.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_CyclePrimarySecondaryOptions(struct SceneHudState *);
void Hud_DrawHealthMeter(struct SceneHudState *, u32, u32, u32, u32);
void Hud_DrawHealthRatio(struct SceneHudState *, u32, u32, u32);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));
void SelectionPanel_RefreshPrimaryIfReady(struct SceneHudState *);
int WirelessGame_ToggleItemMode(void);
void SceneHud_UpdateOptionControls(struct SceneHudState *p)
{
    if (!(gEnginePauseFlags & 1) && p->controlMode <= 2) {
        SceneHud_CyclePrimarySecondaryOptions(p);
        if (p->pulseFrame <= 63)
            Hud_DrawHealthMeter(p, 0, 4, 1, 1);
        else
            Hud_DrawHealthRatio(p, 0, 3, 1);
        if (++p->pulseFrame > 127)
            p->pulseFrame = 0;
        if (gPadState[0].pressed & START_BUTTON)
            Hud_SetUpdateCallback(p, SelectionPanel_RefreshPrimaryIfReady);
        else if (gPadState[0].pressed & SELECT_BUTTON) {
            p->auxiliaryToggle = WirelessGame_ToggleItemMode();
            if (p->auxiliaryToggle)
                Anim_LoadKeyframe(&p->controlAnimation, &p->controlAnimationResource, 0x1B, 1);
            else
                Anim_LoadKeyframe(&p->controlAnimation, &p->controlAnimationResource, 0x1C, 1);
        }
    }
}
