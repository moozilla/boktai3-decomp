#include "ui/pause/scene_hud_display.h"
#include "global.h"
u32 PauseMenu_UpdateSpriteMotion(struct SceneHudState *, u32);
void PauseMenu_ApplyItemSlot(struct SceneHudState *, u32);
void Sound_PlaySong(u32);
void Hud_SetInteractionCallback(struct SceneHudState *, void (*)(void), s32);
void SceneHud_ShowActionResultText(void);
void SceneMenuPanel_AdvanceAfterMotion(struct SceneHudState *panel)
{
    if (PauseMenu_UpdateSpriteMotion(panel, 0)) {
        if (++panel->actionTransferDelay > 7) {
            Sound_PlaySong(269);
            panel->motionWidgets[0].flags |= 1;
            PauseMenu_ApplyItemSlot(panel, panel->actionSelection);
            Hud_SetInteractionCallback(panel, SceneHud_ShowActionResultText, 1);
        }
    }
}
