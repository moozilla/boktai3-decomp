#include "ui/pause/scene_hud_display.h"
#include "global.h"
u32 PauseMenu_UpdateSpriteMotion(struct SceneHudState *, u32);
u32 PauseMenu_GetPlayerStatusValue(struct SceneHudState *);
void PauseMenu_StartPaletteTransition(struct SceneHudState *, u16, u32, s32);
void PauseMenu_ApplyItemSlot(struct SceneHudState *, u32);
void Sound_PlaySong(u32);
void Hud_SetInteractionCallback(struct SceneHudState *, void (*)(void), s32);
void PauseMenu_OnItemUseDelayUpdate(void);
void SceneMenuPanel_FinishMotionDelay(struct SceneHudState *panel)
{
    if (PauseMenu_UpdateSpriteMotion(panel, 0)) {
        if (++panel->actionTransferDelay > 7) {
            panel->motionWidgets[0].flags |= 1;
            PauseMenu_ApplyItemSlot(panel, panel->actionSelection);
            PauseMenu_StartPaletteTransition(panel, 366, PauseMenu_GetPlayerStatusValue(panel), 16);
            Sound_PlaySong(269);
            Hud_SetInteractionCallback(panel, PauseMenu_OnItemUseDelayUpdate, 1);
        }
    }
}
