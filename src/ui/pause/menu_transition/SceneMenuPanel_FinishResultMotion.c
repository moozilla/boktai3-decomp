#include "ui/pause/scene_hud_display.h"
#include "global.h"
u32 PauseMenu_UpdateSpriteMotion(struct SceneHudState *, u32);
u32 PauseMenu_GetPlayerStatusValue(struct SceneHudState *);
void PauseMenu_StartPaletteTransition(struct SceneHudState *, u16, u32, s32);
void Sound_PlaySong(u32);
void Hud_SetInteractionCallback(struct SceneHudState *, void (*)(void), s32);
void MenuTransition_UpdateWidgetFlicker(void);
void MenuTransition_AnimateMetersToTarget(void);
void SceneMenuPanel_FinishResultMotion(struct SceneHudState *panel)
{
    if (PauseMenu_UpdateSpriteMotion(panel, 0)) {
        if (++panel->actionTransferDelay > 7) {
            panel->motionWidgets[0].flags |= 1;
            PauseMenu_StartPaletteTransition(panel, 366, PauseMenu_GetPlayerStatusValue(panel), 16);
            Sound_PlaySong(269);
            if (panel->actionTransferBonus == 0)
                Hud_SetInteractionCallback(panel, MenuTransition_UpdateWidgetFlicker, 1);
            else
                Hud_SetInteractionCallback(panel, MenuTransition_AnimateMetersToTarget, 1);
        }
    }
}
