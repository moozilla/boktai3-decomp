#include "global.h"
#include "ui/pause/scene_hud_display.h"
#define SceneHud_TickWidgetMotion  PauseMenu_UpdateSpriteMotion
#define SceneHud_BeginPaletteBlend PauseMenu_StartPaletteTransition
#define SceneHud_SetWidgetPalette  PauseMenu_SetSpritePalette
void Hud_SetInteractionCallback(void *, void (*)(void), int);
void PauseMenu_SetSpritePalette(void *, u32);
void PauseMenu_StartPaletteTransition(void *, u32, u32, s32);
u32 PauseMenu_UpdateSpriteMotion(void *, u32);
u32 PauseMenu_GetPlayerStatusValue(void *);
void SceneHud_TickActionResult(void);
void SceneHud_AnimateActionResult(struct SceneHudState *s)
{
    s16 keyframe;
    s32 mode;
    u32 palette;
    if (!PauseMenu_UpdateSpriteMotion(s, 0))
        return;
    if (++s->actionTransferDelay <= 7)
        return;
    s->motionWidgets[0].flags |= 1;
    PauseMenu_StartPaletteTransition(s, 0x16E, PauseMenu_GetPlayerStatusValue(s), 16);
    if (!s->actionTransferBonus) {
        keyframe = 13;
        mode = 2;
        palette = 0x3A8;
    } else {
        keyframe = 13;
        mode = 1;
        palette = 0x3A9;
    }
    Anim_SetKeyframes(&s->motionWidgets[14], &s->actionResultResources[s->actionTransferBonus],
                      keyframe, mode, 4);
    PauseMenu_SetSpritePalette(&s->motionWidgets[14], palette);
    Sound_PlaySong(0x10D);
    Hud_SetInteractionCallback(s, SceneHud_TickActionResult, 1);
}
